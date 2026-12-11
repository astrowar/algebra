// ── Definitions for <algebra/eliminate.hpp> (compiled once, not per TU)───────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/eliminate/eliminate.hpp>

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::eliminate {

auto eliminate_inner(
    UCond system,
    std::vector<std::string> vars)
    -> EliminateResult {

    if (system->op == Condition::Op::Or) {
        std::vector<UCond> results;
        for (auto& ch : system->children) {
            auto sub = eliminate_inner(ch->clone(), vars);
            results.push_back(std::move(sub.condition));
        }
        return {Condition::connective(Condition::Op::Or, std::move(results)),
                true, "disjunction"};
    }

    std::vector<UExpr> eqs;
    if (!to_equation_list(*system, eqs))
        return {std::move(system), false, "unsupported"};

    std::string method = "substitution";
    for (auto& v : vars) {
        // Resolve the NAME once per eliminated variable: from here on the module
        // carries an identity, not text (P4). Unresolvable names yield an invalid
        // Var that matches nothing — the honest shape, never a guessed symbol.
        const Var target = find_var(v);
        bool via = false;
        auto tmp = eliminate_one(std::move(eqs), target, &via);
        // Reusing the moved-from vector as the destination of a swap is the
        // intended pattern: `eqs` is fully repopulated here, not read.
        eqs.swap(tmp);   // NOLINT(bugprone-use-after-move)
        // Check if the variable was actually eliminated
        for (auto& eq : eqs) {
            if (has_var(*eq, target))
                return {from_equation_list(eqs), false, "incomplete"};
        }
        if (via) method = "resultant";
    }

    return {from_equation_list(eqs), true, method};
}
}  // namespace algebra::detail::eliminate

namespace algebra {

auto eliminate(UCond system,
               std::vector<std::string> vars)
    -> EliminateResult {
    return detail::eliminate::eliminate_inner(std::move(system), std::move(vars));
}
}  // namespace algebra
