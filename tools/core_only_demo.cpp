// ── CORE-ONLY link proof (ctest: core.only) ──────────────────────────────────────────
// This program links `algebra_core` and NOTHING else — no parser, no report layer, no
// frontend archive. Its job is to prove the two claims the split exists for:
//
//   1. a C++ program can use the library without ever seeing text input; and
//   2. the CORE still OWNS SYMBOL NAMES: interning hands back a SymbolId, the registry
//      holds the name bytes (arena, process lifetime), and decode goes id -> string_view.
//
// Expressions are built from factories (variable/number/add/pow…), which is exactly what
// an embedded user does when its input arrives as ids or as structured data instead of a
// source string. Output goes into a caller buffer via Expr::print() — no stream, no port.
#include <algebra/core.hpp>
#include <algebra/funclib/funclib.hpp>

#include <cstdio>
#include <string>

namespace {
int failures = 0;

void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        ++failures;
    }
}
}  // namespace

int main() {
    // Boot-time warm-up (the ESP32 setup() case): resolve the standard vocabulary once so
    // every dispatch below is an integer compare. Reported, never hidden -- a tiny registry
    // budget may legitimately refuse some of them.
    const std::size_t missing = algebra::funclib::warm_standard_vocabulary();
    check(missing == 0, "standard vocabulary resolved at warm-up");

    // (2) names live in core: intern -> id -> decode, with no parser anywhere.
    const algebra::SymbolId x = algebra::intern_name("x");
    const algebra::SymbolId y = algebra::intern_name("y");
    check(x != algebra::kNoSymbol && y != algebra::kNoSymbol, "intern returned an id");
    check(x != y, "distinct names got distinct ids");
    check(algebra::name_of(x) == "x", "id decodes back to its name");
    check(algebra::make_var("x").id() == x, "Var handle carries the same id");

    // (1) the transforms work on trees built by hand: (x+y)^2 expanded, differentiated.
    auto sum = algebra::Expr::add(algebra::Expr::variable("x"), algebra::Expr::variable("y"));
    auto sq = algebra::Expr::pow(std::move(sum), algebra::Expr::number_int(2));
    check(sq != nullptr, "(x+y)^2 built from factories");

    auto expanded = algebra::simplify(algebra::expand(std::move(sq)));
    check(expanded != nullptr, "expand+simplify run in core-only mode");

    auto d = algebra::derivative(expanded->clone(), "x");
    check(d != nullptr, "derivative runs in core-only mode");

    // Numeric evaluation: numbers are core values, no text involved.
    auto val = algebra::Expr::number_int(6).get()->evaluate();
    check(val.ok(), "integer evaluates");

    // Equality between two hand-built but identical trees.
    auto a1 = algebra::Expr::mul(algebra::Expr::variable("x"), algebra::Expr::variable("x"));
    auto a2 = algebra::Expr::pow(algebra::Expr::variable("x"), algebra::Expr::number_int(2));
    auto eq = algebra::check_equality(*a1, *a2, algebra::EqualityContext{},
                                      algebra::EqualityOptions{});
    check(eq.status == algebra::EqualityStatus::Equal, "x*x == x^2 recognized");

    // Presentation is a BUFFER, not a device: print() returns text the caller owns.
    const std::string printed = expanded->print();
    check(!printed.empty(), "printing produces a caller-owned buffer");

    std::printf("core-only: %s | d/dx = %s | names '%.*s'/'%.*s' | vocab_refusals=%zu\n",
                printed.c_str(), d ? d->print().c_str() : "<null>",
                static_cast<int>(algebra::name_of(x).size()), algebra::name_of(x).data(),
                static_cast<int>(algebra::name_of(y).size()), algebra::name_of(y).data(),
                missing);
    return failures == 0 ? 0 : 1;
}