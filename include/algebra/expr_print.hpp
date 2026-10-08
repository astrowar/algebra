#pragma once
// ── Expression tree — printing (internal) ─────────────────────────────────────
// The body of Expr::print_into(), split out of expr.hpp so both stay ≤ 200
// lines. Instantiated on first use, by which time Expr<N> is complete.
#include <algebra/expr_core.hpp>

#include <sstream>
#include <string>

namespace algebra {
namespace detail {

// Operator precedence ranks for parenthesization (lower binds looser).
inline constexpr int prec_add = 0;
inline constexpr int prec_mul = 1;
inline constexpr int prec_pow = 2;

// Print with parenthesization relative to parent_prec (see Expr::print).
template <Numeric N>
void print_into_impl(std::ostringstream& os, const Expr<N>& n, int parent_prec) {
        int my_prec = prec_add;

        switch (n.op) {
            case Expr<N>::Op::Number:   os << n.value; return;
            case Expr<N>::Op::Variable: os << n.name;  return;

            case Expr<N>::Op::Neg:
                os << '-';
                print_into_impl(os, *n.lhs, prec_pow);
                return;

            case Expr<N>::Op::Add:
            case Expr<N>::Op::Sub:
                my_prec = prec_add; break;
            case Expr<N>::Op::Mul:
                my_prec = prec_mul; break;
            case Expr<N>::Op::Pow:
                my_prec = prec_pow; break;
            default: break;
        }

        bool need_parens = my_prec < parent_prec;
        if (need_parens) os << '(';

        switch (n.op) {
            case Expr<N>::Op::Add:
                print_into_impl(os, *n.lhs, my_prec);
                if (n.rhs->op == Expr<N>::Op::Number && n.rhs->value < N{}) {
                    os << " - " << -n.rhs->value;
                } else if (n.rhs->op == Expr<N>::Op::Neg) {
                    os << " - ";
                    print_into_impl(os, *n.rhs->lhs, my_prec);
                } else {
                    os << " + ";
                    print_into_impl(os, *n.rhs, my_prec);
                }
                break;
            case Expr<N>::Op::Sub:
                print_into_impl(os, *n.lhs, my_prec);
                os << " - ";
                print_into_impl(os, *n.rhs, my_prec);
                break;
            case Expr<N>::Op::Mul:
                if (n.lhs->is_number(N{1})) {
                    print_into_impl(os, *n.rhs, my_prec);
                } else if (n.lhs->op == Expr<N>::Op::Number && n.rhs->op == Expr<N>::Op::Variable) {
                    os << n.lhs->value << n.rhs->name;
                } else if (n.rhs->op == Expr<N>::Op::Number && n.lhs->op == Expr<N>::Op::Variable) {
                    os << n.rhs->value << n.lhs->name;
                } else if (n.lhs->op == Expr<N>::Op::Variable && n.rhs->op == Expr<N>::Op::Variable) {
                    // Print variables in alphabetical order
                    if (n.lhs->name > n.rhs->name) {
                        os << n.rhs->name << " * " << n.lhs->name;
                    } else {
                        os << n.lhs->name << " * " << n.rhs->name;
                    }
                } else {
                    print_into_impl(os, *n.lhs, my_prec);
                    os << " * ";
                    print_into_impl(os, *n.rhs, my_prec);
                }
                break;
            case Expr<N>::Op::Div:
                print_into_impl(os, *n.lhs, my_prec);
                os << " / ";
                print_into_impl(os, *n.rhs, my_prec);
                break;
            case Expr<N>::Op::Pow:
                print_into_impl(os, *n.lhs, my_prec + 1);
                os << '^';
                if (n.rhs->op == Expr<N>::Op::Number) {
                    os << n.rhs->value;
                } else {
                    print_into_impl(os, *n.rhs, my_prec + 1);
                }
                break;
            case Expr<N>::Op::Apply:
                if (n.name == "fact" && n.args.size() == 1) {
                    print_into_impl(os, *n.args[0], prec_pow);
                    os << '!';
                } else {
                    os << n.name << '(';
                    for (std::size_t i = 0; i < n.args.size(); ++i) {
                        if (i) os << ", ";
                        print_into_impl(os, *n.args[i], prec_add);
                    }
                    os << ')';
                }
                break;
            default: break;
        }

        if (need_parens) os << ')';
}

} // namespace detail
} // namespace algebra
