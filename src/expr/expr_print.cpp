// ── Definitions for <algebra/expr_print.hpp> (compiled once, not per TU)──────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <expr.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/expr/expr.hpp>
#include <algebra/expr/expr_print.hpp>

#include <limits>
#include <sstream>
#include <string>

namespace algebra::detail::expr {

auto num_key(const NumValue& v) -> std::string {
    // A complex leaf keys on its full text: to_real() is NaN for complex, and
    // every complex value would collapse onto "nan" — grouping distinct
    // constants as like terms.
    if (v.is_complex()) return to_string(v);
    // Explicit per-kind formatting (the numeric headers carry no stream
    // operators). Same text as the old `os << v`: integral values of any
    // kind print as their integer, non-integral rationals as p/q, reals as
    // the promoted double at max_digits10. int/rational go through std::to_string
    // (a plain buffer append); ostringstream stays only for the real path, where
    // the max_digits10 precision matters and the locale-independent round trip
    // through the stream is what the key has always produced.
    if (const auto iv = v.as_int())
        return std::to_string(*iv);
    if (v.is_rational()) {
        const Rational q = v.to_rational();
        return std::to_string(q.numerator()) + "/" + std::to_string(q.denominator());
    }
    std::ostringstream os;
    if (v.is_real())
        os.precision(std::numeric_limits<double>::max_digits10);
    os << v.to_real();
    return os.str();
}

// A Rational leaf is not an atom: `x^1/2` reparses as (x^1)/2 and `1/2^x` as
// 1/(2^x), so printing the value `1/2` glued together loses the tree (same
// family as R13 — the printer is part of the value contract). Emit it the way the
// parser builds it — `p / q`, a mul-precedence expression — and parenthesize it
// wherever a tighter operator would swallow part of it.
void print_num(std::ostringstream& os, const NumValue& v, int parent_prec) {
    if (v.is_complex()) { os << to_string(v); return; }    // level A: best-effort text
    if (auto iv = v.as_int()) { os << *iv; return; }        // integers, and x/1
    if (!v.is_exact()) { os << v.to_real(); return; }       // Real leaves as before
    const Rational q = v.to_rational();
    const bool need_parens = parent_prec > prec_mul;
    if (need_parens) os << '(';
    os << q.numerator() << " / " << q.denominator();
    if (need_parens) os << ')';
}

void print_into_impl(std::ostringstream& os, const Expr& n, int parent_prec, int depth, int max_depth) {
        if (max_depth >= 0 && depth > max_depth) {
            os << "...";
            return;
        }

        int my_prec = prec_add;

        // Function application is self-delimiting (name(…)) — it never
        // needs parentheses, whatever the parent operator is.
        if (n.op == Expr::Op::Apply) {
            if (n.name() == "fact" && n.args().size() == 1) {
                print_into_impl(os, *n.args()[0], prec_pow, depth + 1, max_depth);
                os << '!';
            } else {
                os << n.name() << '(';
                for (std::size_t i = 0; i < n.args().size(); ++i) {
                    if (i) os << ", ";
                    print_into_impl(os, *n.args()[i], prec_add, depth + 1, max_depth);
                }
                os << ')';
            }
            return;
        }

        switch (n.op) {
            case Expr::Op::Number:   print_num(os, n.num(), parent_prec); return;
            case Expr::Op::Variable: os << n.name();  return;

            case Expr::Op::Neg:
                my_prec = prec_neg; break;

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
            case Expr::Op::Neg:
                os << '-';
                print_into_impl(os, *n.lhs, prec_pow, depth + 1, max_depth);
                break;
            case Expr::Op::Add:
                print_into_impl(os, *n.lhs, my_prec, depth + 1, max_depth);
                if (n.rhs->op == Expr::Op::Number && n.rhs->num() < NumValue{std::int64_t{0}}) {
                    auto pos = -n.rhs->num();               // the Add carried "- c"
                    if (auto iv = pos.as_int()) os << " - " << *iv;
                    else { os << " - "; print_num(os, pos, prec_mul); }
                } else if (n.rhs->op == Expr::Op::Neg) {
                    os << " - ";
                    // The Neg is folded into the " - ", so what follows is read
                    // under a leading minus: only things binding tighter than the
                    // minus may print flat. An Add/Sub operand would be swallowed —
                    // `A - (b + c)` printed as `A - b + c` re-parses to A-b+c, and
                    // an engine-built sum does reach this shape (`Add(x, Neg(Add(…)))`
                    // from combine_add_terms/flatten_add). See ISSUES.md R28.
                    print_into_impl(os, *n.rhs->lhs, prec_mul, depth + 1, max_depth);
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
                } else if (n.lhs->op == Expr::Op::Number && n.lhs->num().as_int()
                           && n.rhs->op == Expr::Op::Variable) {
                    // juxtaposition is only safe for an integer coefficient:
                    // "1/3x" would reparse as a division chain, not as (1/3)*x
                    os << *n.lhs->num().as_int() << n.rhs->name();
                } else if (n.rhs->op == Expr::Op::Number && n.rhs->num().as_int()
                           && n.lhs->op == Expr::Op::Variable) {
                    os << *n.rhs->num().as_int() << n.lhs->name();
                } else if (n.lhs->op == Expr::Op::Variable && n.rhs->op == Expr::Op::Variable) {
                    // Print variables in alphabetical order
                    if (n.lhs->name() > n.rhs->name()) {
                        os << n.rhs->name() << " * " << n.lhs->name();
                    } else {
                        os << n.lhs->name() << " * " << n.rhs->name();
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
                // The exponent goes through the normal precedence machinery: a
                // Rational exponent has to come out parenthesized, or `x^1/2`
                // reparses as `x/2`.
                print_into_impl(os, *n.rhs, my_prec + 1, depth + 1, max_depth);
                break;
            default: break;
        }

        if (need_parens) os << ')';
}
}  // namespace algebra::detail::expr
