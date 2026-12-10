// ── Function registry — the table (U_SUBSTITUTION.md §6) ──────────────────────
// Every function name known to the library lives here, once. The rule hooks are
// plain builders mirroring the integration engine's combinators; each antiderivative
// they produce is confirmed by the derivative oracle in the test suites (never by
// printed form). Adding a function = one row (+ a hook when it has a rule).
#include <algebra/funclib/funclib.hpp>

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
    std::vector<UExpr> a;
    a.push_back(arg.clone());
    return Expr::apply(fn, std::move(a));
}

// Same, for an argument node we already own (moved in, not cloned).
auto app1_own(std::string_view fn, UExpr arg) -> UExpr {
    std::vector<UExpr> a;
    a.push_back(std::move(arg));
    return Expr::apply(fn, std::move(a));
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

} // namespace algebra::funclib