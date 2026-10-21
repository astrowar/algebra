// ── Definitions for <algebra/expr_print.hpp> (compiled once, not per TU)──────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <expr.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/expr/expr.hpp>
#include <algebra/expr/expr_print.hpp>

#include <sstream>
#include <string>

namespace algebra::detail::expr {

void print_into_impl(std::ostringstream& os, const Expr& n, int parent_prec, int depth, int max_depth) {
        if (max_depth >= 0 && depth > max_depth) {
            os << "...";
            return;
        }

        int my_prec = prec_add;

        // Function application is self-delimiting (name(…)) — it never
        // needs parentheses, whatever the parent operator is.
        if (n.op == Expr::Op::Apply) {
            if (n.name == "fact" && n.args.size() == 1) {
                print_into_impl(os, *n.args[0], prec_pow, depth + 1, max_depth);
                os << '!';
            } else {
                os << n.name << '(';
                for (std::size_t i = 0; i < n.args.size(); ++i) {
                    if (i) os << ", ";
                    print_into_impl(os, *n.args[i], prec_add, depth + 1, max_depth);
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
                print_into_impl(os, *n.lhs, prec_pow, depth + 1, max_depth);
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
                print_into_impl(os, *n.lhs, my_prec, depth + 1, max_depth);
                if (n.rhs->op == Expr::Op::Number && n.rhs->num < NumValue{std::int64_t{0}}) {
                    os << " - " << -n.rhs->num;
                } else if (n.rhs->op == Expr::Op::Neg) {
                    os << " - ";
                    print_into_impl(os, *n.rhs->lhs, my_prec, depth + 1, max_depth);
                } else {
                    os << " + ";
                    print_into_impl(os, *n.rhs, my_prec, depth + 1, max_depth);
                }
                break;
            case Expr::Op::Sub:
                print_into_impl(os, *n.lhs, my_prec, depth + 1, max_depth);
                os << " - ";
                // The subtrahend binds looser than '-' for Add/Sub only:
                // "a - (b + c)" must parenthesize, "a - b*c" must not.
                print_into_impl(os, *n.rhs, prec_mul, depth + 1, max_depth);
                break;
            case Expr::Op::Mul:
                if (n.lhs->is_one()) {
                    print_into_impl(os, *n.rhs, my_prec, depth + 1, max_depth);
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
                    print_into_impl(os, *n.lhs, my_prec, depth + 1, max_depth);
                    os << " * ";
                    // "a * b/c" reparses as (a*b)/c: a Div/Mul/Add
                    // right-hand factor needs parentheses — a left-leaning
                    // printed Add would be reassociated as
                    // (a * b) * c, not a * (b * c).
                    print_into_impl(os, *n.rhs, prec_pow, depth + 1, max_depth);
                }
                break;
            case Expr::Op::Div:
                // "a + b / c" reparses correctly; "(a + b) / c" needs them.
                print_into_impl(os, *n.lhs, prec_mul, depth + 1, max_depth);
                os << " / ";
                // "a / b*c" reparses as (a/b)*c: only operands binding
                // tighter than Div (Pow, atoms) may stay unparenthesized.
                print_into_impl(os, *n.rhs, prec_pow, depth + 1, max_depth);
                break;
            case Expr::Op::Pow:
                print_into_impl(os, *n.lhs, my_prec + 1, depth + 1, max_depth);
                os << '^';
                if (n.rhs->op == Expr::Op::Number) {
                    os << n.rhs->num;
                } else {
                    print_into_impl(os, *n.rhs, my_prec + 1, depth + 1, max_depth);
                }
                break;
            default: break;
        }

        if (need_parens) os << ')';
}
}  // namespace algebra::detail::expr
