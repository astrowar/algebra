// ── product_pairs demo: print every structural decomposition f = g*h ─────────
// Usage: algebra_pairs ["expr" ...]     (default: the showcase list below)
// Each pair is marked ✓ when simplify(g*h) matches simplify(f); ✗ pairs are
// reported but flagged — the consumer decides. This is an evaluation tool for
// the decomposition, not a claim of completeness over arbitrary real scalings.
#include <algebra/manipulation/product_pairs.hpp>
#include <algebra/parser/parser.hpp>

#include <cstdio>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    std::vector<std::string> inputs;
    for (int i = 1; i < argc; ++i)
        inputs.emplace_back(argv[i]);
    if (inputs.empty()) {
        inputs = {"6*x^2",         "(x-1)*(x+1)", "x^3+x", "x*exp(x)", "(x+1)/(x^2+1)",
                  "sin(x)*cos(x)", "2*x/(x^2+1)", "x^2/y", "x^(-2)*y"};
    }
    for (const auto& src : inputs) {
        auto e = algebra::parse(src);
        std::printf("f = %s\n", src.c_str());
        if (!e) {
            std::printf("  (parse failed)\n\n");
            continue;
        }
        const auto pairs = algebra::collect_product_pairs(*e);
        std::printf("  %zu pair(s):%s\n", pairs.size(),
                    pairs.size() == 1 ? "  <- unique: this IS the answer" : "");
        for (const auto& p : pairs) {
            std::printf("    [%c] (%s) * (%s)\n", p.verified ? '+' : '?', p.g->print().c_str(),
                        p.h->print().c_str());
        }
        std::printf("\n");
        std::fflush(stdout);
    }
    return 0;
}