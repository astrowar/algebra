// ── User-defined functions at runtime (see the header) ────────────────────────
// Pure composition of existing machinery: make_rule validates and compiles the
// trees, funclib vetoes shadowing built-ins, FunctionSemantics carries
// the argument requirement. Nothing here evaluates — definitions unfold through
// the rewrite engine like every other rule.
#include <algebra/rules/definitions.hpp>

#include <string>
#include <utility>
#include <vector>

namespace algebra {
namespace {

auto apply1(const std::string& fn, UExpr a) -> UExpr {
    std::vector<UExpr> v;
    v.push_back(std::move(a));
    return Expr::apply(fn, std::move(v));
}

} // namespace

auto define_function(const std::string& name, const std::string& var,
                     UExpr body, const UserFunctionProps& props)
    -> std::optional<FunctionDefinition> {
    if (name.empty() || var.empty() || !body)
        return std::nullopt;
    // The registry owns built-in knowledge; a definition may not shadow it.
    if (funclib::known(name))
        return std::nullopt;

    FunctionDefinition def;
    def.name  = name;
    def.props = props;

    // Expansion: f(t) := body — one binding, single simultaneous pass.
    auto expand = make_rule(apply1(name, Expr::variable(var)), {var},
                            std::move(body), {var}, "def:" + name);
    if (!expand)
        return std::nullopt;
    def.expand = std::move(*expand);

    // Declared symmetry becomes reflection rules (the user-function twin of
    // the family folds in rules_trig/hyper): odd reflects with a minus, even
    // does not change the value.
    if (props.parity == funclib::Parity::Odd || props.parity == funclib::Parity::Even) {
        auto neg_pattern = apply1(name, Expr::neg(Expr::variable(var)));
        auto pos         = Expr::variable(var);
        UExpr replacement = (props.parity == funclib::Parity::Odd)
                                ? Expr::neg(apply1(name, UExpr(pos->clone())))
                                : apply1(name, std::move(pos));
        auto sym = make_rule(std::move(neg_pattern), {var},
                             std::move(replacement), {var}, "sym:" + name);
        if (!sym)
            return std::nullopt;
        def.symmetry.push_back(std::move(*sym));
    }

    // Domain knowledge: the argument requirement travels to the equality
    // context / analyze_domain registries; purity is preserved (a definition
    // is a value map, never a side effect).
    def.semantics.pure           = true;
    def.semantics.arg_requirement = props.arg_domain;
    return def;
}

} // namespace algebra