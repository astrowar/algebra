// ── Definitions for <algebra/condition_detail.hpp> (compiled once, not per TU)────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <condition.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/condition/condition.hpp>
#include <algebra/condition/condition_detail.hpp>

#include <map>
#include <optional>
#include <sstream>

namespace algebra::detail::condition {

void print_into_impl(std::ostringstream& os, const Condition& c,
                     int parent_prec) {
    using Op = Condition::Op;
    int my_prec = prec_atom;
    switch (c.op) {
        case Op::Or:  my_prec = prec_or;  break;
        case Op::And: my_prec = prec_and; break;
        case Op::Not: my_prec = prec_not; break;
        default: break;
    }
    const bool parens = my_prec < parent_prec;
    if (parens) os << '(';
    switch (c.op) {
        case Op::True:  os << "True"; break;
        case Op::False: os << "False"; break;
        case Op::Not:
            os << '!';
            print_into_impl(os, *c.sub, prec_not + 1);
            break;
        case Op::And: {
            for (std::size_t i = 0; i < c.children.size(); ++i) {
                if (i) os << " && ";
                auto& ch = *c.children[i];
                // A Or nested in an And needs parens: (a || b) && c
                const int child_prec =
                    ch.op == Op::Or ? prec_or : (ch.op == Op::Not ? prec_not : prec_atom);
                print_into_impl(os, ch, child_prec > my_prec ? child_prec : my_prec + 1);
            }
            break;
        }
        case Op::Or: {
            for (std::size_t i = 0; i < c.children.size(); ++i) {
                if (i) os << " || ";
                auto& ch = *c.children[i];
                // An And nested in an Or needs parens: (a && b) || c
                const int child_prec =
                    ch.op == Op::And ? prec_and : (ch.op == Op::Not ? prec_not : prec_atom);
                print_into_impl(os, ch, child_prec > my_prec ? child_prec : my_prec + 1);
            }
            break;
        }
        default:   // comparison atom: sides are pure arithmetic (no parens needed)
            os << c.lhs->print() << ' ' << cmp_symbol(c.op) << ' ' << c.rhs->print();
            break;
    }
    if (parens) os << ')';
}
}  // namespace algebra::detail::condition

namespace algebra {

auto Condition::print() const -> std::string {
    std::ostringstream os;
    detail::condition::print_into_impl(os, *this, 0);
    return os.str();
}
}  // namespace algebra
