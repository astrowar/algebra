// ── Definitions for <algebra/condition_detail.hpp> (compiled once, not per TU)────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <condition.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/condition/condition.hpp>
#include <algebra/core/key_list.hpp>
#include <functional>
#include <algebra/core/text_sink.hpp>
#include "core/condition/condition_detail.hpp"

#include <map>
#include <optional>

namespace algebra::detail::condition {

void print_into_impl(text::Sink& os, const Condition& c,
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
    if (parens) os.put('(');
    switch (c.op) {
        case Op::True:  os.put("True"); break;
        case Op::False: os.put("False"); break;
        case Op::Not:
            os.put("!");
            print_into_impl(os, *c.sub, prec_not + 1);
            break;
        case Op::And: {
            for (std::size_t i = 0; i < c.children.size(); ++i) {
                if (i) os.put(" && ");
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
                if (i) os.put(" || ");
                auto& ch = *c.children[i];
                // An And nested in an Or needs parens: (a && b) || c
                const int child_prec =
                    ch.op == Op::And ? prec_and : (ch.op == Op::Not ? prec_not : prec_atom);
                print_into_impl(os, ch, child_prec > my_prec ? child_prec : my_prec + 1);
            }
            break;
        }
        default:   // comparison atom: sides are pure arithmetic (no parens needed)
            os.put(c.lhs->print());
            os.put(' ');
            os.put(cmp_symbol(c.op));
            os.put(' ');
            os.put(c.rhs->print());
            break;
    }
    if (parens) os.put(')');
}

}  // namespace algebra::detail::condition

namespace algebra {

auto Condition::print() const -> std::string {
    detail::text::Sink os;
    detail::condition::print_into_impl(os, *this, 0);
    return os.str();
}

// Free variables of a condition: gathered through the library's single key store
// (core/key_list.hpp) — one sort body for the whole tree, not one per includer.
auto Condition::free_variables() const -> detail::KeyList {
    detail::KeyList out;
    std::function<void(const Condition&)> walk = [&](const Condition& c) {
        switch (c.op) {
            case Condition::Op::True:
            case Condition::Op::False: break;
            case Condition::Op::Not: walk(*c.sub); break;
            case Condition::Op::And:
            case Condition::Op::Or:
                for (auto& ch : c.children) walk(*ch);
                break;
            default:
                for (auto v : expr_free_variable_names(c.lhs)) out.add(v);
                for (auto v : expr_free_variable_names(c.rhs)) out.add(v);
        }
    };
    walk(*this);
    out.sort_asc();
    out.dedup_sorted();
    return out;
}

}  // namespace algebra
