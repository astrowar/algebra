// Expression tests — user-defined functions at runtime (UD): definitions as
// rules, declared parity as reflection rules, semantics mapping, and the
// built-in shadowing veto.
#include "expression_framework.hpp"

#include <algebra/derivative/derivative.hpp>
#include <algebra/domain/domain.hpp>
#include <algebra/rules/definitions.hpp>
#include <algebra/rewrite/replace.hpp>

#include <iostream>
#include <string>
#include <vector>

namespace expr_tests {

auto run_user_functions() -> void {
    using namespace algebra;
    std::cout << "\n== User-defined functions (UD) ==\n";

    // UD-01: f(x) := 2x+3 unfolds everywhere; after unfolding it is plain
    // algebra — the derivative module sees a polynomial, no special knowledge.
    {
        auto def = define_function("f", "x", parse("2*x + 3"));
        bool ok = def && std::string_view(def->expand.name).find("def:f") != std::string::npos;
        if (ok) {
            auto r = replace_all(parse("f(x)^2 + f(x)"), def->expand);
            ok = r.expression->print().find("f") == std::string::npos;   // no f left
            auto d = derivative(UExpr(r.expression->clone()), "x");
            ok = ok && d && d->print().find("f") == std::string::npos;
        }
        test::check("UD-01 definition unfolds and downstream modules see algebra", ok,
                    def ? def->expand.name : std::string{"<refused>"});
    }

    // UD-02: symbolic parameters stay symbolic — f(y) with body a*y+b binds y.
    {
        auto def = define_function("h", "x", parse("a*x + b"));
        bool ok = def && def->symmetry.empty();
        if (ok) {
            auto r = replace_all(parse("h(q) + 1"), def->expand);
            auto s = r.expression->print();
            ok = s.find("f") == std::string::npos && s.find("q") != std::string::npos;
        }
        test::check("UD-02 symbolic-parameter definition binds the argument", ok);
    }

    // UD-03: odd parity generates the reflection rule f(-x) → -f(x).
    {
        auto def = define_function("g", "x", parse("x^3"),
                                   UserFunctionProps{funclib::Parity::Odd, true, true,
                                                     ArgDomain::Any});
        bool ok = def && def->symmetry.size() == 1;
        if (ok) {
            auto r = replace_all(parse("g(-y)"), def->symmetry[0]);
            auto s = r.expression->print();
            // -g(y): a leading minus around the application, y preserved
            ok = s.size() > 3 && s[0] == '-' && s.find("y") != std::string::npos;
        }
        test::check("UD-03 odd declaration yields the reflection rule", ok,
                    def && !def->symmetry.empty()
                        ? replace_all(parse("g(-y)"), def->symmetry[0]).expression->print()
                        : std::string{"<no symmetry>"});
    }

    // UD-04: even parity reflects without the minus; continuous/differentiable
    // hypotheses are carried, never silently consumed.
    {
        auto def = define_function("w", "x", parse("x^2"),
                                   UserFunctionProps{funclib::Parity::Even, false, false,
                                                     ArgDomain::NonNegative});
        bool ok = def && def->symmetry.size() == 1 && !def->props.continuous
                && !def->props.differentiable;
        if (ok) {
            auto r = replace_all(parse("w(-z)"), def->symmetry[0]);
            auto s = r.expression->print();
            ok = !s.empty() && s[0] != '-';   // w(z), no minus
        }
        test::check("UD-04 even reflection + hypotheses carried", ok);
    }

    // UD-05: arg_domain maps onto FunctionSemantics for the equality context.
    {
        auto def = define_function("L", "x", parse("log(x)"),
                                   UserFunctionProps{funclib::Parity::None, true, true,
                                                     ArgDomain::Positive});
        test::check("UD-05 arg_domain lands in FunctionSemantics",
                    def && def->semantics.arg_requirement == ArgDomain::Positive
                    && def->semantics.pure);
    }

    // UD-06: shadowing a built-in is refused — the registry owns that name.
    {
        bool refused_sin = !define_function("sin", "x", parse("x"));
        bool refused_log = !define_function("log", "x", parse("x"));
        bool refused_empty = !define_function("", "x", parse("x"));
        bool ok_name_free = define_function("zz", "x", nullptr) == std::nullopt;
        test::check("UD-06 built-in names and null bodies are refused",
                    refused_sin && refused_log && refused_empty && ok_name_free);
    }
}

} // namespace expr_tests