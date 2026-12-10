// ── Declarative axiom registry (see the header) ───────────────────────────────
// Validation + the same-LHS contradiction scan. The scan goes through the
// equality engine's conservative default context: only a DECISIVE NotEqual is a
// conflict — redundancy (Equal) and inconclusiveness (Unknown) report nothing,
// matching the house contract that Unknown never masquerades as a verdict.
#include <algebra/rules/axioms.hpp>

#include <algebra/equality/equality_check.hpp>
#include <algebra/funclib/funclib.hpp>
#include <algebra/parser/parser.hpp>
#include <algebra/parser/parser_condition.hpp>

#include <string>
#include <utility>
#include <vector>

namespace algebra {

auto make_axiom(std::string id, UExpr lhs, UExpr rhs, UCond domain) -> std::optional<Axiom> {
    if (id.empty() || !lhs || !rhs || !domain)
        return std::nullopt;
    // A constant-false domain scopes the axiom to no value at all.
    if (domain->op == Condition::Op::False)
        return std::nullopt;
    Axiom a;
    a.id     = std::move(id);
    a.lhs    = std::move(lhs);
    a.rhs    = std::move(rhs);
    a.domain = std::move(domain);
    return a;
}

auto make_axiom_from_text(const std::string& id, const std::string& lhs_src,
                          const std::string& rhs_src, const std::string& domain_src,
                          std::string* err) -> std::optional<Axiom> {
    auto lhs = parse(lhs_src, default_variable_names(), kMaxParseDepth, err);
    if (!lhs) {
        if (err) *err = "axiom lhs: " + *err;
        return std::nullopt;
    }
    auto rhs = parse(rhs_src, default_variable_names(), kMaxParseDepth, err);
    if (!rhs) {
        if (err) *err = "axiom rhs: " + *err;
        return std::nullopt;
    }
    auto dom = parse_condition(domain_src, default_variable_names(), kMaxParseDepth, err);
    if (!dom) {
        if (err) *err = "axiom domain: " + *err;
        return std::nullopt;
    }
    return make_axiom(id, std::move(lhs), std::move(rhs), std::move(dom));
}

auto axiom_name_vetoed(const std::string& name) -> bool {
    return funclib::known(name);
}

auto clone_axiom(const Axiom& a) -> std::optional<Axiom> {
    if (!a.lhs || !a.rhs || !a.domain)
        return std::nullopt;
    Axiom c;
    c.id     = a.id;
    c.lhs    = a.lhs->clone();
    c.rhs    = a.rhs->clone();
    c.domain = a.domain->clone();
    return c;
}

auto clone_axiom_bundle(const FunctionAxioms& fa) -> std::optional<FunctionAxioms> {
    FunctionAxioms out;
    out.name = fa.name;
    for (const auto& a : fa.axioms) {
        auto c = clone_axiom(a);
        if (!c)
            return std::nullopt;
        out.axioms.push_back(std::move(*c));
    }
    return out;
}

auto declare_axioms(const std::string& name, std::vector<Axiom> axs)
    -> std::optional<FunctionAxioms> {
    if (name.empty() || axiom_name_vetoed(name) || axs.empty())
        return std::nullopt;
    for (const auto& a : axs)
        if (!a.lhs || !a.rhs || !a.domain)
            return std::nullopt;
    FunctionAxioms fa;
    fa.name   = name;
    fa.axioms = std::move(axs);
    return fa;
}

auto find_axiom_conflicts(const AxiomSet& axs) -> ConflictReport {
    ConflictReport report;
    if (axs.size() > kMaxAxiomCompare) {
        report.complete = false;   // an incomplete scan never claims cleanliness
        return report;
    }
    for (std::size_t i = 0; i < axs.size(); ++i) {
        for (std::size_t j = i + 1; j < axs.size(); ++j) {
            // Same asserted pattern? Only then can the two right-hand sides
            // contradict each other directly.
            if (!structurally_equal(*axs[i].lhs, *axs[j].lhs))
                continue;
            auto res = equals(*axs[i].rhs, *axs[j].rhs);
            if (res.status == EqualityStatus::NotEqual)
                report.pairs.emplace_back(axs[i].id, axs[j].id);
        }
    }
    return report;
}

} // namespace algebra