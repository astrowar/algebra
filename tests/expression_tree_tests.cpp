// Expression tests — Expression tree (ET) section: parse structure,
// associativity, precedence, and the name-disambiguation rule.
#include "expression_framework.hpp"

#include <iostream>

namespace expr_tests {

auto run_tree() -> void {
    std::cout << "\n== Expression Tree (ET) ==\n";
    using namespace algebra;
    using Op = Expr<int>::Op;

    // ET-01: 2*x + 3 → Add(Mul(2,x), 3)
    {
        auto e = parse<int>("2*x + 3");
        bool ok = e->op == Op::Add
               && e->lhs->op == Op::Mul
               && e->lhs->lhs->is_number(2)
               && e->lhs->rhs->is_var("x")
               && e->rhs->is_number(3);
        test::check_structure("ET-01", ok, "2*x + 3 = Add(Mul(2,x), 3)");
    }
    // ET-02: (x+2)*y → Mul(Add(x,2), y)
    {
        auto e = parse<int>("(x + 2)*y");
        bool ok = e->op == Op::Mul
               && e->lhs->op == Op::Add
               && e->lhs->lhs->is_var("x")
               && e->lhs->rhs->is_number(2)
               && e->rhs->is_var("y");
        test::check_structure("ET-02", ok, "(x+2)*y = Mul(Add(x,2), y)");
    }
    // ET-03: x^2^3 → Pow(x, Pow(2,3)) (right-associative)
    {
        auto e = parse<int>("x^2^3");
        bool ok = e->op == Op::Pow && e->lhs->is_var("x")
               && e->rhs->op == Op::Pow && e->rhs->lhs->is_number(2)
               && e->rhs->rhs->is_number(3);
        test::check_structure("ET-03", ok, "x^2^3 = Pow(x, Pow(2, 3))");
    }
    // ET-04: f(x,y,z) → Apply f, 3 ordered args
    {
        auto e = parse<int>("f(x,y,z)");
        bool ok = e->op == Op::Apply && e->name == "f"
               && e->args.size() == 3
               && e->args[0]->is_var("x")
               && e->args[1]->is_var("y")
               && e->args[2]->is_var("z");
        test::check_structure("ET-04", ok, "f(x,y,z) = Apply(f, [x,y,z])");
    }
    // ET-05: x+y and y+x are NOT structurally equal (no commutativity)
    {
        auto a = parse<int>("x+y");
        auto b = parse<int>("y+x");
        bool ok = !structurally_equal(*a, *b);
        test::check_structure("ET-05", ok, "x+y !~ y+x (structurally)");
    }
    // ET-06: -x^2 → Neg(Pow(x, 2)) — ^ binds tighter than unary '-'
    {
        auto e = parse<int>("-x^2");
        bool ok = e->op == Op::Neg
               && e->lhs->op == Op::Pow
               && e->lhs->lhs->is_var("x")
               && e->lhs->rhs->is_number(2);
        test::check_structure("ET-06", ok, "-x^2 = Neg(Pow(x, 2))");
    }
    // ET-07 (spec): x(y+1) = Mul(x, Add(y,1)) via implicit multiplication.
    // x is a default variable, so a name followed by '(' is a product when
    // the name is in the variable set, not a function call.
    {
        auto e = parse<int>("x(y+1)");
        bool ok = e->op == Op::Mul
               && e->lhs->is_var("x")
               && e->rhs->op == Op::Add
               && e->rhs->lhs->is_var("y")
               && e->rhs->rhs->is_number(1);
        test::check_structure("ET-07", ok, "x(y+1) = Mul(x, Add(y,1))  [x is a variable]");
    }
    // ET-07b: disambiguation override — with x removed from the variable
    // set, x(y+1) becomes a function call Apply(x, [y+1]).
    {
        auto e = parse<int>("x(y+1)", std::set<std::string>{"y"});
        bool ok = e->op == Op::Apply && e->name == "x"
               && e->args.size() == 1
               && e->args[0]->op == Op::Add
               && e->args[0]->lhs->is_var("y")
               && e->args[0]->rhs->is_number(1);
        test::check_structure("ET-07b", ok, "x(y+1) = Apply(x, [y+1])  [x not a variable]");
    }
    // Precedence regression guards for the unary-minus fix
    {
        auto e = parse<int>("x^-2");
        bool ok = e->op == Op::Pow && e->lhs->is_var("x")
               && e->rhs->op == Op::Neg && e->rhs->lhs->is_number(2);
        test::check_structure("ET-pre", ok, "x^-2 = Pow(x, Neg(2))");
    }
    {
        auto e = parse<int>("2^-3");
        bool ok = e->op == Op::Pow && e->lhs->is_number(2)
               && e->rhs->op == Op::Neg && e->rhs->lhs->is_number(3);
        test::check_structure("ET-pre", ok, "2^-3 = Pow(2, Neg(3))");
    }
    {
        auto e = parse<int>("-x^2*y");
        bool ok = e->op == Op::Mul
               && e->lhs->op == Op::Neg
               && e->lhs->lhs->op == Op::Pow
               && e->rhs->is_var("y");
        test::check_structure("ET-pre", ok, "-x^2*y = Mul(Neg(Pow(x,2)), y)");
    }
    {
        auto e = parse<int>("--x");
        bool ok = e->op == Op::Neg && e->lhs->op == Op::Neg
               && e->lhs->lhs->is_var("x");
        test::check_structure("ET-pre", ok, "--x = Neg(Neg(x))");
    }
    std::cout << "  all expression-tree tests passed\n";
}

}  // namespace expr_tests
