// U-substitution suite probe (U_SUBSTITUTION.md §8.1, U057–U068) against the
// Integration Engine v2. The acceptance criterion is oracle-based, never printed
// form: PASS = Status::Success and d/dx F == f (Equal is a proof, Unknown is
// accepted, NotEqual would be a wrong answer); UNEVAL = honest refusal (also a
// pass of the no-fabrication contract); anything else is a defect.
//   g++ -std=c++20 -Iinclude tools/usub_probe.cpp -o usub \
//       -Lbuild-gcc -lalgebra
#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/integration_engine/engine.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/parser/parser.hpp>
#include <algebra/simplify/simplify.hpp>

#include <cstdio>
#include <string_view>
#include <vector>

namespace {

using namespace algebra;

struct Case { const char* id; const char* src; std::string_view var; };

auto deriv_ok(const Expr& F, const Expr& f, std::string_view var) -> bool {
    auto df = derivative(UExpr(F.clone()), var);
    if (!df) return false;
    auto sd = simplify(std::move(df));
    auto si = simplify(UExpr(f.clone()));
    if (!sd || !si) return false;
    if (structurally_equal(*sd, *si)) return true;
    EqualityOptions opts;
    opts.domain_policy = DomainPolicy::CommonDomain;
    return equals(*sd, *si, opts).status != EqualityStatus::NotEqual;
}

} // namespace

int main() {
    const std::vector<Case> cases = {
        {"U057", "2*x*(x^2+1)^7", "x"},
        {"U058", "6*x^2*(2*x^3+5)^9", "x"},
        {"U059", "2*x*exp(x^2)*exp(exp(x^2))", "x"},
        {"U060", "4*x*exp(2*x^2+1)*(exp(2*x^2+1)+3)^8", "x"},
        {"U061", "2*x/((x^2+1)*log(x^2+1))", "x"},
        {"U062", "12*x^2/((2*x^3+1)*log(2*x^3+1))", "x"},
        {"U063", "6*x^2*sqrt(2*x^3+5)", "x"},
        {"U064", "8*x^3/(x^4+1)^(3/2)", "x"},
        {"U065", "6*x^2*cos(2*x^3+1)", "x"},
        {"U066", "6*x^2/(1+(2*x^3+1)^2)", "x"},
        {"U067", "2*z*exp(z^2)*exp(exp(z^2))", "z"},
        {"U068", "2*z/(z^2+1)*(log(z^2+1))^7", "z"},
    };
    int pass = 0, unev = 0, wrong = 0;
    for (const auto& c : cases) {
        auto e = parse(c.src);
        if (!e) { std::printf("%s PARSE-FAIL %s\n", c.id, c.src); ++wrong; continue; }
        auto r = engine::integrate(*e, c.var);
        if (r.status == engine::Status::Success && r.antiderivative) {
            const bool ok = deriv_ok(*r.antiderivative, *e, c.var);
            std::printf("%s %-8s %-42s F=%s%s\n", c.id, ok ? "PASS" : "WRONG",
                        c.src, r.antiderivative->print().c_str(),
                        r.verified ? "" : " (unverified!)");
            ok ? ++pass : ++wrong;
        } else {
            std::printf("%s %-8s %-42s (refusal: %s)\n", c.id, "UNEVAL", c.src,
                        r.status == engine::Status::ResourceLimit ? "ResourceLimit"
                                                                  : "Unevaluated");
            ++unev;
        }
    }
    std::printf("\nPASS=%d/%zu  UNEVAL=%d  WRONG=%d\n", pass, cases.size(), unev, wrong);
    return wrong == 0 ? 0 : 1;
}