// ── TEXT-IN boundary (frontend): the only place that turns source text into trees ───
// Two public entry points accept SOURCE TEXT and parse it at runtime:
//   * make_axiom_from_text(id, lhs_src, rhs_src, domain_src)  — <algebra/rules/axioms.hpp>
//   * simplify(e, assumptions, err)                           — <algebra/simplify/simplify_context.hpp>
// Their declarations stay in the core headers (no parser type appears there), but their
// DEFINITIONS live here so that `libalgebra_core.a` links with ZERO reference to the
// parser: an ESP32 program that links only the core gets every transformation and can
// hold symbol names/ids, and reaches this file only when it wants text input — which on
// a bare target arrives through a serial port / I2C / screen, i.e. the FRONTEND's job.
//
// Core stays device-free by construction: no stdio stream, no console, no parser. What
// core may do is format into a caller buffer (snprintf into memory, detail::text::Sink).
#include <algebra/parser/parser.hpp>
#include <algebra/parser/parser_condition.hpp>
#include <algebra/rules/axioms.hpp>
#include <algebra/simplify/simplify_context.hpp>

#include <algebra/elementary/elementary_rules.hpp>
#include <algebra/equality/equality_check.hpp>

#include <string>
#include <string_view>
#include <utility>

namespace algebra {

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

auto simplify(UExpr e, std::string_view assumptions, std::string* err) -> UExpr {
    if (assumptions.empty()) return simplify(std::move(e));
    auto cond = parse_condition(assumptions, default_variable_names(), kMaxParseDepth, err);
    if (!cond) return nullptr;   // malformed assumption context
    auto ctx = detail::simplify::assumptions::extract_context(*to_nnf(std::move(cond)));
    if (std::string verr = ctx.validate(); !verr.empty()) {
        if (err) *err = "simplify: " + verr;
        return nullptr;
    }
    auto t = simplify(std::move(e));
    t = detail::elementary::context_rules_pass(std::move(t), ctx);
    return simplify(std::move(t));
}

}  // namespace algebra