// ── Definitions for <algebra/rational_form.hpp> (compiled once, not per TU)───────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/rational/rational_form.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>

namespace algebra::detail::rational {

auto monomial_degree(const polynomial::Monomial& m) -> std::int64_t {
    std::int64_t d = 0;
    for (const auto& [name, deg] : m) d += deg;
    return d;
}

auto map_within(const polynomial::CoefficientMap& m, int max_monomials,
                std::int64_t max_degree) -> bool {
    if (static_cast<int>(m.size()) > max_monomials) return false;
    for (const auto& [mon, c] : m)
        if (monomial_degree(mon) > max_degree) return false;
    return true;
}

auto collect_symbols(const Expr& e,
                     std::set<std::string>& out) -> void {
    using E = Expr;
    switch (e.op) {
        case E::Op::Number:   break;
        case E::Op::Variable: out.insert(e.name); break;
        case E::Op::Neg:      collect_symbols(*e.lhs, out); break;
        case E::Op::Add:
        case E::Op::Sub:
        case E::Op::Mul:
        case E::Op::Div:
        case E::Op::Pow:      collect_symbols(*e.lhs, out);
                              collect_symbols(*e.rhs, out);
                              break;
        case E::Op::Apply:
            for (const auto& a : e.args) collect_symbols(*a, out);
            break;
    }
}
}  // namespace algebra::detail::rational
