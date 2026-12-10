#pragma once
// ── User-defined functions at runtime ─────────────────────────────────────────
// define_function(name, var, body, props) compiles a FUNCTION DEFINITION into
// the pieces the library already consumes — no new evaluation machinery:
//
//   * the expansion rule  f(t) := body[t/x]  (a Rule; replace_all/apply_rules
//     unfold every occurrence, after which all modules see plain algebra);
//   * reflection rules when parity is declared (odd: f(-x) → -f(x);
//     even: f(-x) → f(x)) — the same knowledge funclib's Parity carries for
//     built-ins, now declarable for user functions;
//   * FunctionSemantics for the domain analysis / equality context (the
//     argument requirement of the body's family).
//
// The property set mirrors what SymPy's function model expresses as class
// assumptions, sized to this library: parity reuses funclib::Parity;
// continuous/differentiable are HYPOTHESES the definition carries (refine and
// the equality engine read them where conditions matter — today they are
// recorded, never silently assumed); arg_domain maps onto ArgDomain.
//
// Redefining a BUILT-IN name (anything funclib knows) is refused with nullopt:
// the registry owns built-in knowledge, and a shadowing rule would fork it.

#include <algebra/domain/domain.hpp>
#include <algebra/funclib/funclib.hpp>
#include <algebra/rewrite/rule.hpp>

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra {

struct UserFunctionProps {
    funclib::Parity parity = funclib::Parity::None;  // symmetricidade declarada
    bool continuous      = true;                     // hipótese registrada, nunca suposta
    bool differentiable  = true;                     // idem
    ArgDomain arg_domain = ArgDomain::Any;  // exigência sobre o argumento
};

struct FunctionDefinition {
    std::string name;
    Rule expand;                 // f(t) := body — o que torna f algébrica visível
    std::vector<Rule> symmetry;  // vazia sem paridade; senão f(−x) ↔ ±f(x)/f(x)
    FunctionSemantics semantics;  // para EqualityContext.functions / analyze_domain
    UserFunctionProps props;     // hipóteses preservadas para consumidores futuros
};

// Builds the bundle. Returns nullopt on: null body, an empty name, a name the
// function registry already knows, or a malformed pattern/template (delegated
// to make_rule's validation). `var` is the formal variable of the body.
[[nodiscard]] auto define_function(const std::string& name, const std::string& var,
                                   UExpr body, const UserFunctionProps& props = {})
    -> std::optional<FunctionDefinition>;

} // namespace algebra