#include <algebra/expr.hpp>
#include <algebra/parser.hpp>
#include <algebra/manipulation.hpp>
#include <iostream>

int main() {
    using namespace algebra;

    auto e1 = parse("1+1");
    std::cout << e1->print() << " = " << e1->evaluate() << "\n";

    auto e2 = parse("2+x+x+x*x");
    std::cout << e2->print() << "\n";
    auto e2s = simplify(std::move(e2));
    std::cout << "  → " << e2s->print() << "\n";

    auto e3 = parse("-(-(-1))");
    auto e3s = simplify(std::move(e3));
    std::cout << "  → " << e3s->print() << "\n";

    // Mixed numeric kinds in one tree: Int + Real leaves (1 + 3.14).
    auto e4 = parse("1+3.14");
    std::cout << e4->print() << " = " << e4->evaluate() << "\n";

    // pi is a reserved constant (Variable) that evaluates to a Real.
    auto e5 = parse("1+pi");
    std::cout << e5->print() << " = " << e5->evaluate() << "\n";

    return 0;
}
