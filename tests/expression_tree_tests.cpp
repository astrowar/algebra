// Expression tests — Expression tree (ET) section: parse structure,
// associativity, precedence, and the name-disambiguation rule.
#include "expression_framework.hpp"

#include <iostream>

namespace expr_tests {

auto run_tree() -> void {
    std::cout << "\n== Expression Tree (ET) ==\n";
    using namespace algebra;
    using Op = Expr::Op;

    // ET-01: 2*x + 3 → Add(Mul(2,x), 3)
    {
        auto e = parse("2*x + 3");
        bool ok = e->op == Op::Add
               && e->lhs->op == Op::Mul
               && expr_is_number(e->lhs->lhs, 2)
               && expr_is_var(e->lhs->rhs, "x")
               && expr_is_number(e->rhs, 3);
        test::check_structure("ET-01", ok, "2*x + 3 = Add(Mul(2,x), 3)");
    }
    // ET-02: (x+2)*y → Mul(Add(x,2), y)
    {
        auto e = parse("(x + 2)*y");
        bool ok = e->op == Op::Mul
               && e->lhs->op == Op::Add
               && expr_is_var(e->lhs->lhs, "x")
               && expr_is_number(e->lhs->rhs, 2)
               && expr_is_var(e->rhs, "y");
        test::check_structure("ET-02", ok, "(x+2)*y = Mul(Add(x,2), y)");
    }
    // ET-03: x^2^3 → Pow(x, Pow(2,3)) (right-associative)
    {
        auto e = parse("x^2^3");
        bool ok = e->op == Op::Pow && expr_is_var(e->lhs, "x")
               && e->rhs->op == Op::Pow && expr_is_number(e->rhs->lhs, 2)
               && expr_is_number(e->rhs->rhs, 3);
        test::check_structure("ET-03", ok, "x^2^3 = Pow(x, Pow(2, 3))");
    }
    // ET-04: f(x,y,z) → Apply f, 3 ordered args
    {
        auto e = parse("f(x,y,z)");
        bool ok = e->op == Op::Apply && e->name() == "f"
               && e->args().size() == 3
               && expr_is_var(e->args()[0], "x")
               && expr_is_var(e->args()[1], "y")
               && expr_is_var(e->args()[2], "z");
        test::check_structure("ET-04", ok, "f(x,y,z) = Apply(f, [x,y,z])");
    }
    // ET-05: x+y and y+x are NOT structurally equal (no commutativity)
    {
        auto a = parse("x+y");
        auto b = parse("y+x");
        bool ok = !structurally_equal(*a, *b);
        test::check_structure("ET-05", ok, "x+y !~ y+x (structurally)");
    }
    // ET-06: -x^2 → Neg(Pow(x, 2)) — ^ binds tighter than unary '-'
    {
        auto e = parse("-x^2");
        bool ok = e->op == Op::Neg
               && e->lhs->op == Op::Pow
               && expr_is_var(e->lhs->lhs, "x")
               && expr_is_number(e->lhs->rhs, 2);
        test::check_structure("ET-06", ok, "-x^2 = Neg(Pow(x, 2))");
    }
    // ET-07 (spec): x(y+1) = Mul(x, Add(y,1)) via implicit multiplication.
    // x is a default variable, so a name followed by '(' is a product when
    // the name is in the variable set, not a function call.
    {
        auto e = parse("x(y+1)");
        bool ok = e->op == Op::Mul
               && expr_is_var(e->lhs, "x")
               && e->rhs->op == Op::Add
               && expr_is_var(e->rhs->lhs, "y")
               && expr_is_number(e->rhs->rhs, 1);
        test::check_structure("ET-07", ok, "x(y+1) = Mul(x, Add(y,1))  [x is a variable]");
    }
    // ET-07b: disambiguation override — with x removed from the variable
    // set, x(y+1) becomes a function call Apply(x, [y+1]).
    {
        auto e = parse("x(y+1)", std::set<std::string>{"y"});
        bool ok = e->op == Op::Apply && e->name() == "x"
               && e->args().size() == 1
               && e->args()[0]->op == Op::Add
               && expr_is_var(e->args()[0]->lhs, "y")
               && expr_is_number(e->args()[0]->rhs, 1);
        test::check_structure("ET-07b", ok, "x(y+1) = Apply(x, [y+1])  [x not a variable]");
    }
    // Precedence regression guards for the unary-minus fix
    {
        auto e = parse("x^-2");
        bool ok = e->op == Op::Pow && expr_is_var(e->lhs, "x")
               && e->rhs->op == Op::Neg && expr_is_number(e->rhs->lhs, 2);
        test::check_structure("ET-pre", ok, "x^-2 = Pow(x, Neg(2))");
    }
    {
        auto e = parse("2^-3");
        bool ok = e->op == Op::Pow && expr_is_number(e->lhs, 2)
               && e->rhs->op == Op::Neg && expr_is_number(e->rhs->lhs, 3);
        test::check_structure("ET-pre", ok, "2^-3 = Pow(2, Neg(3))");
    }
    {
        auto e = parse("-x^2*y");
        bool ok = e->op == Op::Mul
               && e->lhs->op == Op::Neg
               && e->lhs->lhs->op == Op::Pow
               && expr_is_var(e->rhs, "y");
        test::check_structure("ET-pre", ok, "-x^2*y = Mul(Neg(Pow(x,2)), y)");
    }
    {
        auto e = parse("--x");
        bool ok = e->op == Op::Neg && e->lhs->op == Op::Neg
               && expr_is_var(e->lhs->lhs, "x");
        test::check_structure("ET-pre", ok, "--x = Neg(Neg(x))");
    }
    
}

}  // namespace expr_tests
