// Expression tests — Pattern matching section (30 structural cases).
#include "expression_framework.hpp"

#include <iostream>

namespace expr_tests {

auto run_match() -> void {
    std::cout << "\n== Pattern matching ==\n";
    // #1
    test::expect_match(
        "(((x+1)*(y-2))^3+sin((x+1)*(y-2))+exp(((x+1)*(y-2))^2))/(((x+1)*(y-2))^2+1)",
        "(a^3+sin(a)+exp(a^2))/(a^2+1)", {"a"}, true);
    // #2
    test::expect_match(
        "(((x+1)*(y-2))^3+sin((x+1)*(y-2))+exp(((x+1)*(y-2))^2))/(((x+1)*(y-3))^2+1)",
        "(a^3+sin(a)+exp(a^2))/(a^2+1)", {"a"}, false);
    // #3
    test::expect_match(
        "(x+y)^2*(z-w)^3+(x+y)^4*(z-w)^5+sin((x+y)*(z-w))",
        "a^2*b^3+a^4*b^5+sin(a*b)", {"a", "b"}, true);
    // #4
    test::expect_match(
        "(x+y)^2*(z-w)^3+(x+y)^4*(z-w)^5+sin((y+x)*(z-w))",
        "a^2*b^3+a^4*b^5+sin(a*b)", {"a", "b"}, false);
    // #5
    test::expect_match(
        "f(g(h(x+1),h(x+1)),g(h(x+1),h(x+1)))",
        "f(g(a,a),g(a,a))", {"a"}, true);
    // #6
    test::expect_match(
        "f(g(h(x+1),h(x+1)),g(h(x+1),h(x+2)))",
        "f(g(a,a),g(a,a))", {"a"}, false);
    // #7
    test::expect_match(
        "(x+1)^2+((x+1)^2+((x+1)^2+((x+1)^2+(x+1)^2)))",
        "a^2+(a^2+(a^2+(a^2+a^2)))", {"a"}, true);
    // #8
    test::expect_match(
        "(x+1)^2+((x+1)^2+((x+1)^2+((x+1)^2+(x+2)^2)))",
        "a^2+(a^2+(a^2+(a^2+a^2)))", {"a"}, false);
    // #9
    test::expect_match(
        "((a+b)*(c+d))*((a+b)*(c+d))*((a+b)*(c+d))*((a+b)*(c+d))",
        "x*x*x*x", {"x"}, true);
    // #10
    test::expect_match(
        "((a+b)*(c+d))*((a+b)*(c+d))*((a+b)*(c+d))*((c+d)*(a+b))",
        "x*x*x*x", {"x"}, false);
    // #11
    test::expect_match(
        "sin(exp(log(sqrt((x^2+y^2)^3+1))))+cos(exp(log(sqrt((x^2+y^2)^3+1))))",
        "sin(a)+cos(a)", {"a"}, true);
    // #12
    test::expect_match(
        "sin(exp(log(sqrt((x^2+y^2)^3+1))))+cos(exp(log(sqrt((y^2+x^2)^3+1))))",
        "sin(a)+cos(a)", {"a"}, false);
    // #13
    test::expect_match(
        "((x+1)*(y+2))^((x+1)*(y+2))+((x+1)*(y+2))^2+2^((x+1)*(y+2))",
        "a^a+a^2+2^a", {"a"}, true);
    // #14
    test::expect_match(
        "((x+1)*(y+2))^((x+1)*(y+2))+((x+1)*(y+2))^2+2^((y+2)*(x+1))",
        "a^a+a^2+2^a", {"a"}, false);
    // #15
    test::expect_match(
        "f(x+1,y+2,x+1,y+2,x+1,y+2,x+1,y+2)",
        "f(a,b,a,b,a,b,a,b)", {"a", "b"}, true);
    // #16
    test::expect_match(
        "f(x+1,y+2,x+1,y+2,x+1,y+2,x+1,y+3)",
        "f(a,b,a,b,a,b,a,b)", {"a", "b"}, false);
    // #17
    test::expect_match(
        "(((x+1)^2+(y+2)^2)^3+sin((x+1)^2+(y+2)^2))^2",
        "((a^2+b^2)^3+sin(a^2+b^2))^2", {"a", "b"}, true);
    // #18
    test::expect_match(
        "(((x+1)^2+(y+2)^2)^3+sin((x+1)^2+(y+3)^2))^2",
        "((a^2+b^2)^3+sin(a^2+b^2))^2", {"a", "b"}, false);
    // #19
    test::expect_match(
        "f(g(a,b),h(g(a,b),k(g(a,b),m(g(a,b),n(g(a,b))))))",
        "f(x,h(x,k(x,m(x,n(x)))))", {"x"}, true);
    // #20
    test::expect_match(
        "f(g(a,b),h(g(a,b),k(g(a,b),m(g(a,b),n(g(a,c))))))",
        "f(x,h(x,k(x,m(x,n(x)))))", {"x"}, false);
    // #21
    test::expect_match(
        "((((x+1)*(y+2))+((z+3)*(w+4)))^2+sin(((x+1)*(y+2))+((z+3)*(w+4))))*exp((((x+1)*(y+2))+((z+3)*(w+4)))^3)",
        "(a^2+sin(a))*exp(a^3)", {"a"}, true);
    // #22
    test::expect_match(
        "((((x+1)*(y+2))+((z+3)*(w+4)))^2+sin(((x+1)*(y+2))+((z+3)*(w+4))))*exp((((x+1)*(y+2))+((z+3)*(w+5)))^3)",
        "(a^2+sin(a))*exp(a^3)", {"a"}, false);
    // #23
    test::expect_match(
        "(x+y)^(z+w)+(x+y)^(z+w)+(x+y)^(z+w)",
        "a^b+a^b+a^b", {"a", "b"}, true);
    // #24
    test::expect_match(
        "(x+y)^(z+w)+(x+y)^(z+w)+(x+y)^(w+z)",
        "a^b+a^b+a^b", {"a", "b"}, false);
    // #25
    test::expect_match(
        "((x+1)/(y-1))^2+sin((x+1)/(y-1))+log((x+1)/(y-1))+exp((x+1)/(y-1))",
        "a^2+sin(a)+log(a)+exp(a)", {"a"}, true);
    // #26
    test::expect_match(
        "((x+1)/(y-1))^2+sin((x+1)/(y-1))+log((x+1)/(y-1))+exp((x+1)/(1-y))",
        "a^2+sin(a)+log(a)+exp(a)", {"a"}, false);
    // #27
    test::expect_match(
        "f(g(x,y),g(x,y),h(g(x,y),g(x,y)),k(g(x,y),h(g(x,y),g(x,y))))",
        "f(a,a,h(a,a),k(a,h(a,a)))", {"a"}, true);
    // #28
    test::expect_match(
        "f(g(x,y),g(x,y),h(g(x,y),g(x,y)),k(g(x,y),h(g(x,y),g(y,x))))",
        "f(a,a,h(a,a),k(a,h(a,a)))", {"a"}, false);
    // #29
    test::expect_match(
        "(sin(x+1)^2+cos(x+1)^2)^((sin(x+1)^2+cos(x+1)^2))",
        "a^a", {"a"}, true);
    // #30
    test::expect_match(
        "(sin(x+1)^2+cos(x+1)^2)^((cos(x+1)^2+sin(x+1)^2))",
        "a^a", {"a"}, false);
}

}  // namespace expr_tests
