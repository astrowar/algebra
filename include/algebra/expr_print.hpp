#pragma once
// ── Expression tree — printing (internal) ─────────────────────────────────────
// The body of Expr::print_into(), split out of expr.hpp so both stay ≤ 200
// lines. Pulled in at the bottom of <algebra/expr.hpp>, by which time Expr
// is complete.
#include <algebra/expr_core.hpp>

#include <sstream>
#include <string>

namespace algebra {
namespace detail {
namespace expr {

// Operator precedence ranks for parenthesization (lower binds looser).
inline constexpr int prec_add = 0;
inline constexpr int prec_mul = 1;
inline constexpr int prec_pow = 2;

// Print with parenthesization relative to parent_prec (see Expr::print).
inline void print_into_impl(std::ostringstream& os, const Expr& n, int parent_prec) {
        int my_prec = prec_add;

        // Function application is self-delimiting (name(…)) — it never
        // needs parentheses, whatever the parent operator is.
        if (n.op == Expr::Op::Apply) {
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
            return;
        }

        switch (n.op) {
            case Expr::Op::Number:   os << n.num; return;
            case Expr::Op::Variable: os << n.name;  return;

            case Expr::Op::Neg:
                os << '-';
                print_into_impl(os, *n.lhs, prec_pow);
                return;

            case Expr::Op::Add:
            case Expr::Op::Sub:
                my_prec = prec_add; break;
            case Expr::Op::Mul:
            case Expr::Op::Div:
                my_prec = prec_mul; break;
            case Expr::Op::Pow:
                my_prec = prec_pow; break;
            default: break;
        }

        bool need_parens = my_prec < parent_prec;
        if (need_parens) os << '(';

        switch (n.op) {
            case Expr::Op::Add:
                print_into_impl(os, *n.lhs, my_prec);
                if (n.rhs->op == Expr::Op::Number && n.rhs->num < NumValue{std::int64_t{0}}) {
                    os << " - " << -n.rhs->num;
                } else if (n.rhs->op == Expr::Op::Neg) {
                    os << " - ";
                    print_into_impl(os, *n.rhs->lhs, my_prec);
                } else {
                    os << " + ";
                    print_into_impl(os, *n.rhs, my_prec);
                }
                break;
            case Expr::Op::Sub:
                print_into_impl(os, *n.lhs, my_prec);
                os << " - ";
                // The subtrahend binds looser than '-' for Add/Sub only:
                // "a - (b + c)" must parenthesize, "a - b*c" must not.
                print_into_impl(os, *n.rhs, prec_mul);
                break;
            case Expr::Op::Mul:
                if (n.lhs->is_one()) {
                    print_into_impl(os, *n.rhs, my_prec);
                } else if (n.lhs->op == Expr::Op::Number && n.rhs->op == Expr::Op::Variable) {
                    os << n.lhs->num << n.rhs->name;
                } else if (n.rhs->op == Expr::Op::Number && n.lhs->op == Expr::Op::Variable) {
                    os << n.rhs->num << n.lhs->name;
                } else if (n.lhs->op == Expr::Op::Variable && n.rhs->op == Expr::Op::Variable) {
                    // Print variables in alphabetical order
                    if (n.lhs->name > n.rhs->name) {
                        os << n.rhs->name << " * " << n.lhs->name;
                    } else {
                        os << n.lhs->name << " * " << n.rhs->name;
                    }
                } else {
                    print_into_impl(os, *n.lhs, my_prec);
                    os << " * ";
                    // "a * b/c" reparses as (a*b)/c: a Div/Mul/Add
                    // right-hand factor needs parentheses — a left-leaning
                    // printed Add would be reassociated as
                    // (a * b) * c, not a * (b * c).
                    print_into_impl(os, *n.rhs, prec_pow);
                }
                break;
            case Expr::Op::Div:
                // "a + b / c" reparses correctly; "(a + b) / c" needs them.
                print_into_impl(os, *n.lhs, prec_mul);
                os << " / ";
                // "a / b*c" reparses as (a/b)*c: only operands binding
                // tighter than Div (Pow, atoms) may stay unparenthesized.
                print_into_impl(os, *n.rhs, prec_pow);
                break;
            case Expr::Op::Pow:
                print_into_impl(os, *n.lhs, my_prec + 1);
                os << '^';
                if (n.rhs->op == Expr::Op::Number) {
                    os << n.rhs->num;
                } else {
                    print_into_impl(os, *n.rhs, my_prec + 1);
                }
                break;
            default: break;
        }

        if (need_parens) os << ')';
}

}  // namespace expr
}  // namespace detail
} // namespace algebra
