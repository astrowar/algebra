#include <algebra/expr.hpp>
#include <algebra/parser.hpp>
#include <algebra/manipulation.hpp>
#include <iostream>

int main() {
    using namespace algebra;

    auto e1 = parse<int>("1+1");
    std::cout << e1->print() << " = " << e1->evaluate() << "\n";

    auto e2 = parse<int>("2+x+x+x*x");
    std::cout << e2->print() << "\n";
    auto e2s = simplify(std::move(e2));
    std::cout << "  → " << e2s->print() << "\n";

    auto e3 = parse<int>("-(-(-1))");
    auto e3s = simplify(std::move(e3));
    std::cout << "  → " << e3s->print() << "\n";

    return 0;
}
