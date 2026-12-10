#pragma once
// ── Variational calculus: Euler–Lagrange equations (jet convention) ───────────
// The SymPy `euler_equations` counterpart, expressed in JET coordinates — the
// honest notation this tree supports today: the trajectory q(t) is represented
// by its coordinate symbol q and its velocity symbol v (plus t when the
// Lagrangian depends on it explicitly), and the acceleration stays FORMAL (the
// equation of motion IS the expression relating them; solving it is solve()'s
// job, not this module's).
//
//   L = L(q, v, t)   →   EL = d/dt(∂L/∂v) − ∂L/∂q = 0
//
// with the total time derivative expanded by the chain rule over the jet list:
//
//   dA/dt = Σ_s (∂A/∂s)·ṡ,    q̇ = v,  v̇ = a (formal),  ṫ = 1
//
// Harmonic example: L = v²/2 − q²/2 gives EL = a + q, i.e. the equation ẍ + x = 0.
// Field theories (u(t,x)): apply euler_lagrange per independent direction with
// that direction's own jet names — see the recipe in the .cpp header comment.
//
// What this module deliberately is NOT yet: substitution-based extraction from
// expressions written as x(t)/D(x)(t) nodes (that needs a formal-derivative
// notation through the parser and function-composition chain rules — funclib
// has no derivative hook yet). Feed it jet-written Lagrangians; the algebra is
// exact rational, every piece goes through the existing derivative/simplify
// modules, and nothing new is fabricated: an unsimplifiable residual stays
// unevaluated rather than guessed.

#include <algebra/expr/expr.hpp>

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra {
namespace variational {

// One entry of the jet list: variable `var` evolves at rate `rate`.
//   rate set        → d var/d(time) is the symbol `rate`   (q→v, v→accel)
//   rate nullopt    → d var/d(time) is 1                   (the time itself)
struct JetTerm {
    std::string var;
    std::optional<std::string> rate;
};

// dA/dtime by the chain rule across the jet list. Variables of A absent from
// the list contribute their full partial (they are constants of the flow only
// if listed — unlisted symbols simply have zero partial here, an explicit
// choice documented at the call site). Exact rational algebra throughout.
[[nodiscard]] auto total_derivative(const Expr& A,
                                    const std::vector<JetTerm>& jets) -> UExpr;

// The Euler–Lagrange expression for L(q, v[, t]): returns d/dt(∂L/∂v) − ∂L/∂q
// simplified. The equation of motion is `result = 0`. `t` empty means the
// Lagrangian has no explicit time dependence (the ṫ term drops out).
[[nodiscard]] auto euler_lagrange(const Expr& L, const std::string& q,
                                  const std::string& v, const std::string& accel,
                                  const std::string& t = {}) -> UExpr;

} // namespace variational
} // namespace algebra