// Integration probe: feed expressions to integrate() and print the full result.
//   g++ -std=c++20 -Iinclude tools/integ_probe.cpp -o iprobe -Lbuild-gcc -lalgebra
#include <algebra/algebra.hpp>
#include <algebra/integration/integration.hpp>

#include <iostream>
#include <string>
#include <vector>

namespace {
auto comp_str(algebra::IntegrationCompletion c) -> std::string {
    switch (c) {
        case algebra::IntegrationCompletion::Complete: return "Complete";
        case algebra::IntegrationCompletion::Partial:  return "Partial";
        default: return "Unevaluated";
    }
}
auto val_str(algebra::IntegrationValidation v) -> std::string {
    switch (v) {
        case algebra::IntegrationValidation::RuleChecked: return "RuleChecked";
        case algebra::IntegrationValidation::DerivativeChecked: return "DerivativeChecked";
        default: return "Unverified";
    }
}
auto cov_str(algebra::IntegrationCoverage c) -> std::string {
    switch (c) {
        case algebra::IntegrationCoverage::OriginalDomainCovered: return "OrigDom";
        case algebra::IntegrationCoverage::ConditionalRegion: return "Cond";
        default: return "Unres";
    }
}

void run(const std::string& s) {
    auto p = algebra::parse(s);
    if (!p) { std::cout << s << "  PARSE-FAIL\n"; return; }
    auto r = algebra::integrate(*p, "x", {});
    std::cout << s << "\n   " << comp_str(r.completion)
              << " val=" << val_str(r.validation)
              << " cov=" << cov_str(r.coverage);
    if (r.primitive) std::cout << "  F=" << r.primitive->print();
    if (!r.validity_conditions.empty()) {
        std::cout << "  cond=";
        for (auto& c : r.validity_conditions) std::cout << "[" << c << "]";
    }
    if (!r.diagnostic.empty()) std::cout << "  diag=" << r.diagnostic;
    for (auto& t : r.residual_terms)
        std::cout << "  resid=" << t.expression->print();
    std::cout << "\n";
    // Independent derivative check of a produced primitive.
    if (r.primitive) {
        auto df = algebra::derivative(algebra::UExpr(r.primitive->clone()), "x");
        auto sd = algebra::simplify(std::move(df));
        auto si = algebra::simplify(algebra::UExpr(p->clone()));
        algebra::EqualityOptions opts;
        opts.domain_policy = algebra::DomainPolicy::CommonDomain;
        auto eq = algebra::equals(*sd, *si, opts);
        std::cout << "   dF/dx = " << sd->print()
                  << "   vs f = " << si->print()
                  << "   -> "
                  << (eq.status == algebra::EqualityStatus::Equal ? "EQUAL"
                      : eq.status == algebra::EqualityStatus::NotEqual ? "NOT-EQ" : "UNKNOWN")
                  << "\n";
    }
}
}

int main(int argc, char** argv) {
    if (argc < 2) return 1;
    if (std::string(argv[1]) == "-batch") {
        std::vector<std::string> batch = {
            "2*x*cos(x^2)*exp(sin(x^2))",
            "sin(x)*cos(x)/(1+sin(x)^2)",
            "(2*x+1)*(x^2+x+1)*exp((x^2+x+1)^2)",
            "sin(x)/(2+cos(x))",
            "cos(x)/(2+sin(x))",
            "x*cos(x^2)*exp(sin(x^2))",
        };
        for (auto& s : batch) run(s);
    } else {
        for (int i = 1; i < argc; ++i) run(argv[i]);
    }
    return 0;
}
