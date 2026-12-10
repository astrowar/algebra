// ── Euler–Lagrange in jet coordinates (see the header) ────────────────────────
// RECIPE for field theories (the SymPy u(t,x) example): call euler_lagrange per
// independent direction with that direction's jets — for L = ut²/2 − ux²/2:
//   euler_lagrange(L, "u", "ut", "utt")        →  utt        (= 0: wave equation)
//   euler_lagrange(L, "u", "ux", "uxx")        →  uxx        (= 0)
// Cross-jet terms (∂/∂ux of a t-derivative) are the user's modelling choice here:
// list only the jets that actually evolve in the differentiation direction —
// an honest truncation boundary, stated rather than hidden.
#include <algebra/variational/euler_lagrange.hpp>

#include <algebra/derivative/derivative.hpp>
#include <algebra/simplify/simplify.hpp>

#include <string>
#include <utility>
#include <vector>

namespace algebra::variational {
namespace {
using E = Expr;

auto rate_expr(const JetTerm& jt) -> UExpr {
    if (jt.rate)
        return E::variable(*jt.rate);
    return E::number_int(1);          // ṫ = 1
}
} // namespace

auto total_derivative(const Expr& A, const std::vector<JetTerm>& jets) -> UExpr {
    UExpr acc;
    for (const auto& jt : jets) {
        auto part = derivative(UExpr(A.clone()), jt.var);   // ∂A/∂var
        if (!part)
            continue;                                        // not differentiable in it
        auto term = E::mul(std::move(part), rate_expr(jt)); // ·ṡ
        acc = acc ? E::add(std::move(acc), std::move(term)) : std::move(term);
    }
    return acc ? simplify(std::move(acc)) : E::number_int(0);
}

auto euler_lagrange(const Expr& L, const std::string& q, const std::string& v,
                    const std::string& accel, const std::string& t) -> UExpr {
    auto Lv = derivative(UExpr(L.clone()), v);              // ∂L/∂v
    if (!Lv)
        return nullptr;                                     // honest refusal
    std::vector<JetTerm> jets{{q, v}, {v, accel}};
    if (!t.empty())
        jets.push_back({t, std::nullopt});                  // ṫ = 1
    auto dLv = total_derivative(*Lv, jets);                 // d/dt(∂L/∂v)
    auto Lq  = derivative(UExpr(L.clone()), q);             // ∂L/∂q
    if (!Lq)
        return nullptr;
    return simplify(E::sub(std::move(dLv), std::move(Lq)));
}

} // namespace algebra::variational