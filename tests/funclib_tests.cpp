// ── Function registry (FL): the table that knows every function ──────────────
// U_SUBSTITUTION.md §6 — one row per function; consumers never hold name
// literals of their own. These checks pin the contract the engine relies on:
// lookup/kind_of/name_of agree with each other, unknown names decline, and
// every rule hook that is advertised builds a node (correctness of the built
// antiderivatives is the integration suite's job, via the derivative oracle).
#include "framework.hpp"

#include <algebra/funclib/funclib.hpp>
#include <algebra/parser/parser.hpp>

namespace expr_tests {

using namespace algebra;

auto run_funclib() -> void {
    test::section("Function Registry (FL)");

    // FL-01: every name the library serves resolves to its own kind.
    constexpr std::pair<std::string_view, funclib::Kind> known_names[] = {
        {"exp", funclib::Kind::Exp},   {"log",  funclib::Kind::Log},
        {"sin", funclib::Kind::Sin},   {"cos",  funclib::Kind::Cos},
        {"tan", funclib::Kind::Tan},   {"cot",  funclib::Kind::Cot},
        {"sec", funclib::Kind::Sec},   {"csc",  funclib::Kind::Csc},
        {"atan", funclib::Kind::Atan}, {"asin", funclib::Kind::Asin},
        {"acos", funclib::Kind::Acos}, {"sinh", funclib::Kind::Sinh},
        {"cosh", funclib::Kind::Cosh}, {"tanh", funclib::Kind::Tanh},
        {"sqrt", funclib::Kind::Sqrt}, {"asinh", funclib::Kind::Asinh},
    };
    bool all_ok = true;
    for (const auto& [name, k] : known_names) {
        const auto* e = funclib::lookup(name);
        all_ok &= e && e->kind == k && funclib::known(name);
    }
    test::check("FL-01 known names resolve to their kind", all_ok, "lookup/known table check");

    // FL-02: an unknown function is unknown — never fabricated into a row.
    test::check("FL-02 unknown name declines",
                funclib::lookup("notafn") == nullptr
                    && funclib::kind_of("notafn") == funclib::Kind::Unknown
                    && !funclib::known("notafn"),
                "unknown name -> nullptr / Unknown");

    // FL-03: name_of round-trips through the table.
    bool rt = true;
    for (std::uint8_t i = 1; i <= static_cast<std::uint8_t>(funclib::Kind::Asinh); ++i) {
        const auto k = static_cast<funclib::Kind>(i);
        const auto n = funclib::name_of(k);
        rt &= !n.empty() && funclib::lookup(n) && funclib::lookup(n)->kind == k;
    }
    rt &= funclib::name_of(funclib::Kind::Unknown).empty();
    test::check("FL-03 name_of round trip", rt, "every kind has exactly one canonical name");

    // FL-04: every advertised hook builds a non-null node when called. Whether
    // the built primitive is CORRECT is verified elsewhere by the derivative
    // oracle; here we pin that no row lies about having a rule.
    auto x = parse("x");
    bool hooks_ok = true;
    if (!x) return;
    for (const auto& [name, k] : known_names) {
        const auto* e = funclib::lookup(name);
        if (!e) continue;
        (void)k;
        if (e->integrate_self && !e->integrate_self(*x)) hooks_ok = false;
        if (e->anti_composed && !e->anti_composed(*x)) hooks_ok = false;
    }
    test::check("FL-04 advertised hooks build nodes", hooks_ok,
                "no row advertises a rule that returns null");

    // FL-05: sec/csc deliberately carry NO direct rule — honesty over coverage
    // (∫sec(x)dx is log|sec+tan|, a family not implemented yet; declining is
    // correct, fabricating would not be).
    test::check("FL-05 sec/csc rows are rule-less",
                funclib::lookup("sec")->integrate_self == nullptr
                    && funclib::lookup("csc")->anti_composed == nullptr,
                "no direct rule claimed where none exists");

    // FL-06: identity dispatch. The CORE compares SymbolIds, never text, so the
    // id path must agree with the name path for every kind — and a kNoSymbol node
    // (intern refusal) must match NOTHING rather than alias onto itself.
    bool id_ok = true;
    for (const auto& [name, k] : known_names) {
        const auto id = funclib::id_of(k);
        id_ok &= id != kNoSymbol && funclib::kind_of(id) == k;
    }
    id_ok &= funclib::kind_of(kNoSymbol) == funclib::Kind::Unknown;
    test::check("FL-06 id dispatch agrees with name dispatch", id_ok,
                "id_of/kind_of round-trip; kNoSymbol is not an identity");

    // FL-07: is_call on parsed trees equals the text check it replaces.
    bool call_ok = true;
    for (const auto& [name, k] : known_names) {
        auto f = parse(std::string(name) + "(x)");
        call_ok &= f && funclib::is_call(*f, k);
        if (f) call_ok &= !funclib::is_call(*f, funclib::Kind::Sin) || k == funclib::Kind::Sin;
    }
    auto bare = parse("x");   // a Variable is never a call
    call_ok &= bare && !funclib::is_call(*bare, funclib::Kind::Exp);
    test::check("FL-07 is_call matches parsed nodes", call_ok,
                "Apply(k)(x) recognized by id; Variable never matches");

    // FL-08: warm-up. The standard vocabulary (functions + constants + conj/re/im) must be
    // resolvable up front so every later dispatch is an integer compare; idempotent, and it
    // reports refusals instead of hiding them (non-zero only under a tiny registry budget).
    const std::size_t missing = funclib::warm_standard_vocabulary();
    // Rigor condicional a espaco: com teto pequeno (ALGEBRA_TINY_REGISTRY) o vocabulario
    // padrao NAO cabe de proposito -- ai a recusa reportada é a resposta certa, e exigir
    // missing==0 blessaria o perfil simbolico em vez de testar o contrato.
    const auto& reg = algebra::detail::symbol_registry();
    const bool plenty = reg.count + 48 <= algebra::kMaxInternedSymbols;
    bool warm_ok = !plenty || missing == 0;
    for (std::uint8_t i = 1; i <= static_cast<std::uint8_t>(funclib::Kind::Ceil); ++i)
        warm_ok &= funclib::id_of(static_cast<funclib::Kind>(i)) != kNoSymbol;
    warm_ok &= algebra::const_id(algebra::MathConst::Pi) != kNoSymbol;
    warm_ok &= algebra::core_op_id(algebra::CoreOp::Conj) != kNoSymbol;
    warm_ok &= funclib::warm_standard_vocabulary() == missing;   // idempotente
    test::check("FL-08 standard vocabulary warms up", warm_ok,
                "every function/constant/operator has an id after warm-up");
}

}  // namespace expr_tests