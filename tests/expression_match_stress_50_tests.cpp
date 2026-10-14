// 50 additional high-stress structural pattern-matching tests.
// Uses the same test::expect_match interface as expression_framework.hpp.
// Intentionally assumes ordered, structural matching (no AC matching).
#include "expression_framework.hpp"
#include <iostream>

namespace expr_tests {

auto run_match_stress_50() -> void {
    std::cout << "\n== Stress A: deeply nested repeated captures ==\n";
    // A: Deep nesting and consistency in a distant occurrence.
    test::expect_match("f(g(h(k(x+1))),g(h(k(x+1))))", "f(a,a)", {"a"}, true); // S01
    test::expect_match("f(g(h(k(x+1))),g(h(k(x+2))))", "f(a,a)", {"a"}, false); // S02
    test::expect_match("f(g(x+1,h(y)),g(x+1,h(y)),g(x+1,h(y)))", "f(a,a,a)", {"a"}, true); // S03
    test::expect_match("f(g(x+1,h(y)),g(x+1,h(y)),g(x+1,h(z)))", "f(a,a,a)", {"a"}, false); // S04
    test::expect_match("f(x+1,g(x+1),h(g(x+1)),k(h(g(x+1))))", "f(a,g(a),h(g(a)),k(h(g(a))))", {"a"}, true); // S05
    test::expect_match("f(x+1,g(x+1),h(g(x+1)),k(h(g(x+2))))", "f(a,g(a),h(g(a)),k(h(g(a))))", {"a"}, false); // S06
    test::expect_match("f((x+y)^2,(x+y)^3,exp(x+y),log(x+y))", "f(a^2,a^3,exp(a),log(a))", {"a"}, true); // S07
    test::expect_match("f((x+y)^2,(x+y)^3,exp(x+y),log(y+x))", "f(a^2,a^3,exp(a),log(a))", {"a"}, false); // S08
    test::expect_match("f(f(f(x)),f(f(x)),f(f(x)))", "f(a,a,a)", {"a"}, true); // S09
    test::expect_match("f(f(f(x)),f(f(x)),f(f(y)))", "f(a,a,a)", {"a"}, false); // S10

    std::cout << "\n== Stress B: interacting metavariables ==\n";
    test::expect_match("f(g(x,y),h(y,x),k(x,y,x))", "f(g(a,b),h(b,a),k(a,b,a))", {"a","b"}, true); // S11
    test::expect_match("f(g(x,y),h(y,x),k(x,y,z))", "f(g(a,b),h(b,a),k(a,b,a))", {"a","b"}, false); // S12
    test::expect_match("f(x+y,x-y,(x+y)*(x-y))", "f(a+b,a-b,(a+b)*(a-b))", {"a","b"}, true); // S13
    test::expect_match("f(x+y,x-y,(x-y)*(x+y))", "f(a+b,a-b,(a+b)*(a-b))", {"a","b"}, false); // S14
    test::expect_match("f(g(x,y,z),g(z,y,x),g(y,x,z))", "f(g(a,b,c),g(c,b,a),g(b,a,c))", {"a","b","c"}, true); // S15
    test::expect_match("f(g(x,y,z),g(z,y,x),g(y,z,x))", "f(g(a,b,c),g(c,b,a),g(b,a,c))", {"a","b","c"}, false); // S16
    test::expect_match("f(x,x^2,x^3,x^4,x^5)", "f(a,a^2,a^3,a^4,a^5)", {"a"}, true); // S17
    test::expect_match("f(x,x^2,x^3,x^4,y^5)", "f(a,a^2,a^3,a^4,a^5)", {"a"}, false); // S18
    test::expect_match("f(x^y,y^x,x^(y^x),y^(x^y))", "f(a^b,b^a,a^(b^a),b^(a^b))", {"a","b"}, true); // S19
    test::expect_match("f(x^y,y^x,x^(y^x),x^(x^y))", "f(a^b,b^a,a^(b^a),b^(a^b))", {"a","b"}, false); // S20

    std::cout << "\n== Stress C: nested rational and unary structure ==\n";
    test::expect_match("f((x+1)/(y-1),sin((x+1)/(y-1)),((x+1)/(y-1))^2)", "f(a,sin(a),a^2)", {"a"}, true); // S21
    test::expect_match("f((x+1)/(y-1),sin((x+1)/(y-1)),((x+1)/(1-y))^2)", "f(a,sin(a),a^2)", {"a"}, false); // S22
    test::expect_match("f(-sin(x+1),-sin(x+1),cos(-sin(x+1)))", "f(a,a,cos(a))", {"a"}, true); // S23
    test::expect_match("f(-sin(x+1),sin(-(x+1)),cos(-sin(x+1)))", "f(a,a,cos(a))", {"a"}, false); // S24
    test::expect_match("f(sqrt(x^2+1),log(sqrt(x^2+1)),exp(log(sqrt(x^2+1))))", "f(a,log(a),exp(log(a)))", {"a"}, true); // S25
    test::expect_match("f(sqrt(x^2+1),log(sqrt(x^2+1)),exp(log(sqrt(x^2+2))))", "f(a,log(a),exp(log(a)))", {"a"}, false); // S26
    test::expect_match("f(g(x/y),g(x/y),h(g(x/y),x/y))", "f(a,a,h(a,b))", {"a","b"}, true); // S27
    test::expect_match("f(g(x/y),g(y/x),h(g(x/y),x/y))", "f(a,a,h(a,b))", {"a","b"}, false); // S28
    test::expect_match("f((x/y)^z,(x/y)^z,log((x/y)^z))", "f(a,a,log(a))", {"a"}, true); // S29
    test::expect_match("f((x/y)^z,(x/y)^z,log((y/x)^z))", "f(a,a,log(a))", {"a"}, false); // S30

    std::cout << "\n== Stress D: literal symbols, functions, and arity ==\n";
    test::expect_match("f(x,g(y),x,g(y))", "f(x,a,x,a)", {"a"}, true); // S31
    test::expect_match("f(y,g(y),y,g(y))", "f(x,a,x,a)", {"a"}, false); // S32
    test::expect_match("f(sin(x),cos(x),tan(x))", "f(sin(a),cos(a),tan(a))", {"a"}, true); // S33
    test::expect_match("f(sin(x),cos(x),tan(y))", "f(sin(a),cos(a),tan(a))", {"a"}, false); // S34
    test::expect_match("f(g(x,y),g(x,y),g(x,y))", "f(a,a,a)", {"a"}, true); // S35
    test::expect_match("f(g(x,y),g(x,y),g(x))", "f(a,a,a)", {"a"}, false); // S36
    test::expect_match("f(x,y,z,w,x,y,z,w)", "f(a,b,c,d,a,b,c,d)", {"a","b","c","d"}, true); // S37
    test::expect_match("f(x,y,z,w,x,y,w,z)", "f(a,b,c,d,a,b,c,d)", {"a","b","c","d"}, false); // S38
    test::expect_match("f(g(x),h(g(x)),k(h(g(x))))", "f(a,h(a),k(h(a)))", {"a"}, true); // S39
    test::expect_match("f(g(x),h(g(x)),k(h(g(y))))", "f(a,h(a),k(h(a)))", {"a"}, false); // S40

    std::cout << "\n== Stress E: large compositions and late failures ==\n";
    test::expect_match("f(a+1,b+2,c+3,d+4,a+1,b+2,c+3,d+4)", "f(p,q,r,s,p,q,r,s)", {"p","q","r","s"}, true); // S41
    test::expect_match("f(a+1,b+2,c+3,d+4,a+1,b+2,c+3,d+5)", "f(p,q,r,s,p,q,r,s)", {"p","q","r","s"}, false); // S42
    test::expect_match("f(g(x,y),h(x,y),k(x,y),m(x,y),n(x,y),g(x,y))", "f(a,b,c,d,e,a)", {"a","b","c","d","e"}, true); // S43
    test::expect_match("f(g(x,y),h(x,y),k(x,y),m(x,y),n(x,y),g(x,z))", "f(a,b,c,d,e,a)", {"a","b","c","d","e"}, false); // S44
    test::expect_match("f((x+y)^2,sin((x+y)^2),exp(sin((x+y)^2)),log(exp(sin((x+y)^2))))", "f(a,sin(a),exp(sin(a)),log(exp(sin(a))))", {"a"}, true); // S45
    test::expect_match("f((x+y)^2,sin((x+y)^2),exp(sin((x+y)^2)),log(exp(sin((x+z)^2))))", "f(a,sin(a),exp(sin(a)),log(exp(sin(a))))", {"a"}, false); // S46
    test::expect_match("f((x+y)*(z+w),((x+y)*(z+w))^2,((x+y)*(z+w))^3,((x+y)*(z+w))^4)", "f(a,a^2,a^3,a^4)", {"a"}, true); // S47
    test::expect_match("f((x+y)*(z+w),((x+y)*(z+w))^2,((x+y)*(z+w))^3,((z+w)*(x+y))^4)", "f(a,a^2,a^3,a^4)", {"a"}, false); // S48
    test::expect_match("f(h(x),h(x),h(x),h(x),h(x),h(x),h(x),h(x))", "f(a,a,a,a,a,a,a,a)", {"a"}, true); // S49
    test::expect_match("f(h(x),h(x),h(x),h(x),h(x),h(x),h(x),h(y))", "f(a,a,a,a,a,a,a,a)", {"a"}, false); // S50
}

} // namespace expr_tests
