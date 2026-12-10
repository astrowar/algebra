// Shared axiom bundles for the Batch B test sections (expression_axiom_eval_tests
// .cpp / expression_axiom_edge_tests.cpp) — house precedent: the equality
// adversarial suites share equality_adversarial.hpp the same way.
#pragma once

#include <algebra/parser/parser.hpp>
#include <algebra/rules/axioms.hpp>

#include <optional>
#include <utility>
#include <vector>

namespace expr_tests {

// f(x)=x·f(x−1) ∀x>0 + knot f(0)=1 — the ℤ⁺-consistent pair (DESIGN §5.1):
// over ℝ it would contradict, over ℤ⁺ it is exactly the factorial.
inline auto mk_axiom_factorial() -> std::optional<algebra::FunctionAxioms> {
    using namespace algebra;
    std::vector<Axiom> set;
    if (auto a = make_axiom_from_text("A1", "f(x)", "x*f(x - 1)", "x > 0"))
        set.push_back(std::move(*a));
    if (auto a = make_axiom_from_text("A2", "f(0)", "1", "True"))
        set.push_back(std::move(*a));
    return declare_axioms("f", std::move(set));
}

} // namespace expr_tests