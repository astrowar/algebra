// ── Function registry — the table (U_SUBSTITUTION.md §6) ──────────────────────
// Every function name known to the library lives here, once. The rule hooks are
// plain builders mirroring the integration engine's combinators; each antiderivative
// they produce is confirmed by the derivative oracle in the test suites (never by
// printed form). Adding a function = one row (+ a hook when it has a rule).
#include <algebra/funclib/funclib.hpp>
#include <algebra/expr/expr_core.hpp>

#include <array>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra::funclib {
namespace {

auto num1() -> NumValue {
    return NumValue{std::int64_t{1}};
}
auto num2() -> NumValue {
    return NumValue{std::int64_t{2}};
}

// f applied to a node already held by the caller (cloned into the argument).
auto app1(std::string_view fn, const Expr& arg) -> UExpr {
    return Expr::app1(fn, arg.clone());   // core builder (U4 audit)
}

// Same, for an argument node we already own (moved in, not cloned).
auto app1_own(std::string_view fn, UExpr arg) -> UExpr {
    return Expr::app1(fn, std::move(arg));   // core builder (U4 audit)
}

// x² (a fresh square of the given node).
auto sq(const Expr& x) -> UExpr {
    return Expr::pow(x.clone(), Expr::number(num2()));
}

// 1 + x² and √(1−x²), shared by the inverse-trig direct rules.
auto one_plus_sq(const Expr& x) -> UExpr {
    return Expr::add(Expr::number(num1()), sq(x));
}
auto sqrt_one_minus_sq(const Expr& x) -> UExpr {
    return app1_own("sqrt", Expr::sub(Expr::number(num1()), sq(x)));
}

// √(1+x²), for the asinh direct rule.
auto sqrt_one_plus_sq(const Expr& x) -> UExpr {
    return app1_own("sqrt", Expr::add(sq(x), Expr::number(num1())));
}

// ── anti_composed hooks: F(g) for ∫ f(g(x))·g'(x) dx (chain-rule reversal) ───

auto exp_ac(const Expr& g) -> UExpr {
    return app1("exp", g);
}
auto sin_ac(const Expr& g) -> UExpr {
    return Expr::neg(app1("cos", g));
}
auto cos_ac(const Expr& g) -> UExpr {
    return app1("sin", g);
}
auto sinh_ac(const Expr& g) -> UExpr {
    return app1("cosh", g);
}
auto cosh_ac(const Expr& g) -> UExpr {
    return app1("sinh", g);
}

auto tanh_ac(const Expr& g) -> UExpr {
    // log(cosh(g)): move-only arguments are built with push_back.
    std::vector<UExpr> a;
    a.push_back(app1("cosh", g));
    return Expr::apply("log", std::move(a));
}

// ∫ log(g)·g' = g·log(g) − g   (the substitution u = g on ∫ln(u)du)
auto log_ac(const Expr& g) -> UExpr {
    return Expr::sub(Expr::mul(g.clone(), app1("log", g)), g.clone());
}

// sqrt(g) = g^(1/2):  ∫ g^(1/2)·g' = g^(3/2)/(3/2).
auto sqrt_ac(const Expr& g) -> UExpr {
    auto e32 = NumValue{std::int64_t{3}} / NumValue{std::int64_t{2}};
    return Expr::div(Expr::pow(g.clone(), Expr::number(e32)), Expr::number(e32));
}

// ── integrate_self hooks: ∫ f(x) dx for inner == x ────────────────────────────

auto exp_is(const Expr& x) -> UExpr {
    return app1("exp", x);
}
auto sin_is(const Expr& x) -> UExpr {
    return Expr::neg(app1("cos", x));
}
auto cos_is(const Expr& x) -> UExpr {
    return app1("sin", x);
}
auto sinh_is(const Expr& x) -> UExpr {
    return app1("cosh", x);
}
auto cosh_is(const Expr& x) -> UExpr {
    return app1("sinh", x);
}
auto tanh_is(const Expr& x) -> UExpr {
    return tanh_ac(x);
}

// ∫ tan(x) = −log(cos(x)) ;  ∫ cot(x) = log(sin(x))
auto tan_is(const Expr& x) -> UExpr {
    auto cos_x = app1("cos", x);
    return Expr::neg(app1_own("log", std::move(cos_x)));
}
auto cot_is(const Expr& x) -> UExpr {
    auto sin_x = app1("sin", x);
    return app1_own("log", std::move(sin_x));
}

// ∫ log(x) = x·log(x) − x
auto log_is(const Expr& x) -> UExpr {
    return log_ac(x);
}

// ∫ atan(x) = x·atan(x) − log(1+x²)/2
auto atan_is(const Expr& x) -> UExpr {
    auto log_term = app1_own("log", one_plus_sq(x));
    auto half = Expr::div(std::move(log_term), Expr::number(num2()));
    return Expr::sub(Expr::mul(x.clone(), app1("atan", x)), std::move(half));
}

// ∫ asin(x) = x·asin(x) + √(1−x²) ;  ∫ acos(x) = x·acos(x) − √(1−x²)
auto asin_is(const Expr& x) -> UExpr {
    return Expr::add(Expr::mul(x.clone(), app1("asin", x)), sqrt_one_minus_sq(x));
}
auto acos_is(const Expr& x) -> UExpr {
    return Expr::sub(Expr::mul(x.clone(), app1("acos", x)), sqrt_one_minus_sq(x));
}

// ∫ asinh(x) = x·asinh(x) − √(1+x²)
auto asinh_is(const Expr& x) -> UExpr {
    return Expr::sub(Expr::mul(x.clone(), app1("asinh", x)), sqrt_one_plus_sq(x));
}

// Hyperbolic parity (same shape as the inverse-trig rows above):
//   ∫ acosh(x) = x·acosh(x) − √(x²−1)
//   ∫ atanh(x) = x·atanh(x) + log(1−x²)/2      (|x| < 1)
auto acosh_is(const Expr& x) -> UExpr {
    auto sq_minus_one = app1_own("sqrt", Expr::sub(sq(x), Expr::number(num1())));
    return Expr::sub(Expr::mul(x.clone(), app1("acosh", x)), std::move(sq_minus_one));
}
auto atanh_is(const Expr& x) -> UExpr {
    // mirror of atan_is with the sign pattern flipped by d/dx atanh = 1/(1−x²)
    auto log_term = app1_own("log", Expr::sub(Expr::number(num1()), sq(x)));
    auto half = Expr::div(std::move(log_term), Expr::number(num2()));
    return Expr::add(Expr::mul(x.clone(), app1("atanh", x)), std::move(half));
}

} // namespace

// ── the table: one row per known function ────────────────────────────────────
namespace {

constexpr Entry table[] = {
    // name, kind, anti_composed, integrate_self, parity — one row per function;
    // adding an ODD/EVEN function is filling this column, not a tree scan.
    {"exp", Kind::Exp, &exp_ac, &exp_is},       {"log", Kind::Log, &log_ac, &log_is},
    {"sin", Kind::Sin, &sin_ac, &sin_is, Parity::Odd},
    {"cos", Kind::Cos, &cos_ac, &cos_is, Parity::Even},
    {"tan", Kind::Tan, nullptr, &tan_is, Parity::Odd},
    {"cot", Kind::Cot, nullptr, &cot_is, Parity::Odd},
    {"sec", Kind::Sec, nullptr, nullptr, Parity::Even},
    {"csc", Kind::Csc, nullptr, nullptr, Parity::Odd},
    {"atan", Kind::Atan, nullptr, &atan_is, Parity::Odd},
    {"asin", Kind::Asin, nullptr, &asin_is, Parity::Odd},
    {"acos", Kind::Acos, nullptr, &acos_is},    {"sinh", Kind::Sinh, &sinh_ac, &sinh_is, Parity::Odd},
    {"cosh", Kind::Cosh, &cosh_ac, &cosh_is, Parity::Even},   {"tanh", Kind::Tanh, &tanh_ac, &tanh_is, Parity::Odd},
    {"sqrt", Kind::Sqrt, &sqrt_ac, nullptr},    {"asinh", Kind::Asinh, nullptr, &asinh_is, Parity::Odd},
    {"acosh", Kind::Acosh, nullptr, &acosh_is}, {"atanh", Kind::Atanh, nullptr, &atanh_is, Parity::Odd},
    // Primitives promoted from scattered name comparisons (H1): registry-owned
    // knowledge, no integration hooks, Family::Other via the fall-through.
    {"fact", Kind::Fact, nullptr, nullptr},     {"abs",   Kind::Abs,   nullptr, nullptr},
    {"sign", Kind::Sign, nullptr, nullptr},     {"floor", Kind::Floor, nullptr, nullptr},
    {"ceil", Kind::Ceil, nullptr, nullptr},
};

} // namespace

auto lookup(std::string_view name) -> const Entry* {
    for (const auto& e : table)
        if (e.name == name)
            return &e;
    return nullptr;
}

auto kind_of(std::string_view name) -> Kind {
    if (const auto* e = lookup(name))
        return e->kind;
    return Kind::Unknown;
}

auto parity_of(Kind k) -> Parity {
    const auto n = name_of(k);
    if (n.empty())
        return Parity::None;
    if (const auto* e = lookup(n))
        return e->parity;
    return Parity::None;
}

auto family_of(Kind k) -> Family {
    switch (k) {
    case Kind::Sin: case Kind::Cos: case Kind::Tan: case Kind::Cot:
    case Kind::Sec: case Kind::Csc:
    case Kind::Asin: case Kind::Acos: case Kind::Atan:
        return Family::Trig;
    case Kind::Sinh: case Kind::Cosh: case Kind::Tanh:
    case Kind::Asinh: case Kind::Acosh: case Kind::Atanh:
        return Family::Hyper;
    case Kind::Exp: case Kind::Log:
        return Family::ExpLog;
    default:
        return Family::Other;
    }
}

auto name_of(Kind k) -> std::string_view {
    if (k == Kind::Unknown)
        return {};
    for (const auto& e : table)
        if (e.kind == k)
            return e.name;
    return {};
}

auto known(std::string_view name) -> bool {
    return lookup(name) != nullptr;
}

// ── Identity dispatch: kind <-> SymbolId, resolved lazily and cached once ─────────
// The id of a name is decided by interning ORDER (first intern wins), which differs
// per entry point — so it can never be a literal here. Resolve on first use, keep the
// result for the process lifetime (ids are never recycled: see symbol_store.hpp).
namespace {
// kNoSymbol = "not resolved yet" AND "cannot be resolved"; both mean the same thing
// to a caller: there is no identity to compare against.
std::array<SymbolId, kKindCount> g_kind_ids{};
bool g_resolved = false;

// Fill the cache once: kind_of(id) must never answer Unknown for a kind that was
// only ever reached by id (never asked about by name). Single-threaded contract,
// same as the registry it caches into.
void resolve_all_kinds() {
    if (g_resolved)
        return;
    g_resolved = true;
    for (std::size_t k = 0; k < kKindCount; ++k)
        (void)id_of(static_cast<Kind>(k));
}
} // namespace

auto id_of(Kind k) -> SymbolId {
    const auto idx = static_cast<std::size_t>(k);
    if (idx >= kKindCount)
        return kNoSymbol;
    SymbolId& slot = g_kind_ids[idx];
    if (slot != kNoSymbol)
        return slot;
    const auto name = name_of(k);
    if (name.empty())
        return kNoSymbol;
    slot = intern_name(name);   // kNoSymbol when the registry refuses (tiny budget)
    return slot;
}

auto warm_standard_vocabulary() -> std::size_t {
    std::size_t missing = 0;
    for (std::size_t k = 1; k < kKindCount; ++k)          // funcoes da tabela
        if (id_of(static_cast<Kind>(k)) == kNoSymbol) ++missing;
    for (std::size_t c = 1; c < 4; ++c)                   // constantes pi/e/i (expr_core)
        if (const_id(static_cast<MathConst>(c)) == kNoSymbol) ++missing;
    for (std::size_t o = 1; o < 4; ++o)                   // operadores conj/re/im
        if (core_op_id(static_cast<CoreOp>(o)) == kNoSymbol) ++missing;
    g_resolved = true;                                   // kind_of pode pular o lazy fill
    return missing;
}

auto kind_of(SymbolId id) -> Kind {
    if (id == kNoSymbol)
        return Kind::Unknown;
    resolve_all_kinds();
    for (std::size_t i = 1; i < kKindCount; ++i)
        if (g_kind_ids[i] == id)
            return static_cast<Kind>(i);
    return Kind::Unknown;
}

auto is_call(const Expr& e, Kind k) -> bool {
    if (e.op != Expr::Op::Apply || k == Kind::Unknown)
        return false;
    const SymbolId id = id_of(k);
    // id == kNoSymbol must NOT match leaves that carry kNoSymbol (a refusal): only an
    // actually-resolved identity may claim a node.
    return id != kNoSymbol && e.sym_id() == id;
}

} // namespace algebra::funclib