// ── Integration Engine v2 — core + direct/recursive/affine strategies ─────────
// See engine.hpp for the design rationale (function-pointer strategies instead
// of the doc's virtual IntegrationStrategy, for binary size).
//
// The engine is three ideas stacked:
//   * a CALLBACK table — each strategy is a plain function pointer (Strategy),
//     tried in order by the first_of combinator;
//   * RECURSION — the linear strategies split f+g / c·f and call solve() back on
//     the parts, so families integrate, not just isolated monomials;
//   * a BUDGET (§12) — a firing counter bounds the combinatorial search, and an
//     exhausted budget is ResourceLimit, never a non-elementary claim.
//
// Strategy families, cheapest/most-specific first:
//   direct (inner == x)  ->  affine substitution (inner == a·x+b)  ->  inverse
//   trig  ->  hyperbolic. Each is one callback; the affine ones share the
//   affine_slope decomposition so the chain-rule reversal is written once.
//
#include <algebra/integration_engine/engine.hpp>

#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/simplify/simplify.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace algebra::engine {
namespace {

// Forward declaration: the recursive strategies call back into the engine.
auto solve(const Expr& e, Context& ctx) -> UExpr;

// ── small helpers ─────────────────────────────────────────────────────────────

auto num1() -> NumValue { return NumValue{std::int64_t{1}}; }
auto num0() -> NumValue { return NumValue{std::int64_t{0}}; }

// The slope `a` of an affine inner function g = a·var + b, or nullopt when g is
// not affine in var (x^2, sin(x), a product of two variables, …). Written once
// and shared by every affine-substitution strategy: the chain-rule reversal
// ∫ f(a·x+b) dx = F(a·x+b)/a is only valid when g' = a is a nonzero constant.
auto affine_slope(const Expr& g, std::string_view var) -> std::optional<NumValue> {
    switch (g.op) {
        case Expr::Op::Variable:
            return std::string_view(g.name()) == var ? std::optional<NumValue>{num1()}
                                                     : std::nullopt;
        case Expr::Op::Number:
            return std::optional<NumValue>{num0()};          // constant: slope 0
        case Expr::Op::Neg:
            if (!g.lhs) return std::nullopt;
            if (auto s = affine_slope(*g.lhs, var)) return num0() - *s;
            return std::nullopt;
        case Expr::Op::Mul: {
            if (!g.lhs || !g.rhs) return std::nullopt;
            // c · h  (c numeric): slope(c·h) = c · slope(h). Covers c·x and
            // c·(affine); a product of two variables falls through to nullopt.
            if (g.lhs->op == Expr::Op::Number) {
                if (auto s = affine_slope(*g.rhs, var)) return g.lhs->num() * *s;
                return std::nullopt;
            }
            if (g.rhs->op == Expr::Op::Number) {
                if (auto s = affine_slope(*g.lhs, var)) return *s * g.rhs->num();
                return std::nullopt;
            }
            return std::nullopt;
        }
        case Expr::Op::Add:
        case Expr::Op::Sub: {
            if (!g.lhs || !g.rhs) return std::nullopt;
            auto ls = affine_slope(*g.lhs, var);
            auto rs = affine_slope(*g.rhs, var);
            if (!ls || !rs) return std::nullopt;
            return g.op == Expr::Op::Add ? std::optional<NumValue>{*ls + *rs}
                                         : std::optional<NumValue>{*ls - *rs};
        }
        default:
            return std::nullopt;                              // Pow(n≠1), Apply, Div…
    }
}

// r / a, but r unchanged when a == 1 (keeps ∫e^x = e^x rather than e^x/1).
auto div_slope(UExpr r, const NumValue& a) -> UExpr {
    if (a == num1()) return r;
    return Expr::div(std::move(r), Expr::number(a));
}

// Build a single-argument application node (UExpr is move-only, so no
// initializer_list): f(clone_of_arg).
auto app1(std::string_view fn, const Expr& arg) -> UExpr {
    std::vector<UExpr> a;
    a.push_back(arg.clone());
    return Expr::apply(fn, std::move(a));
}

// f(var) applied to a freshly built variable leaf (UExpr is move-only, so the
// vector is built with push_back rather than an initializer_list).
auto app_var(std::string_view fn, std::string_view var) -> UExpr {
    std::vector<UExpr> a;
    a.push_back(Expr::variable(var));
    return Expr::apply(fn, std::move(a));
}

// ── direct rules (inner function is exactly the variable) ─────────────────────

// ∫ c dx = c·x
auto const_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Number) return nullptr;
    return Expr::mul(Expr::number(e.num()), Expr::variable(ctx.var));
}

// Read an exponent as a NumValue, folding the parser's unfolded forms: a bare
// Number, a Neg(...) (so x^-2 works), or a Div(Number, Number) (so the exponent
// 1/2 — which the parser keeps as a Div node, not a folded Rational leaf — works).
auto exponent_num(const Expr& e) -> std::optional<NumValue> {
    switch (e.op) {
        case Expr::Op::Number:
            return e.num();
        case Expr::Op::Neg:
            if (e.lhs) {
                if (auto inner = exponent_num(*e.lhs)) return num0() - *inner;
            }
            return std::nullopt;
        case Expr::Op::Div:
            if (e.lhs && e.rhs && e.lhs->op == Expr::Op::Number
                && e.rhs->op == Expr::Op::Number)
                return e.lhs->num() / e.rhs->num();
            return std::nullopt;
        default:
            return std::nullopt;
    }
}

// ∫ x^n dx = x^(n+1)/(n+1) for exact rational n; ∫ x dx is n = 1; ∫ sqrt(x) dx
// is n = 1/2; the n = -1 case is log(x) (matching inv_affine's 1/x -> log(x)).
auto power_rule(const Expr& e, Context& ctx) -> UExpr {
    std::optional<NumValue> n_opt;
    if (e.op == Expr::Op::Pow && e.lhs && e.lhs->op == Expr::Op::Variable
        && std::string_view(e.lhs->name()) == ctx.var && e.rhs) {
        n_opt = exponent_num(*e.rhs);
    } else if (e.op == Expr::Op::Variable && std::string_view(e.name()) == ctx.var) {
        n_opt = num1();
    } else if (e.op == Expr::Op::Apply && e.name() == "sqrt" && e.args().size() == 1
               && e.args()[0] && e.args()[0]->op == Expr::Op::Variable
               && std::string_view(e.args()[0]->name()) == ctx.var) {
        n_opt = NumValue{std::int64_t{1}} / NumValue{std::int64_t{2}};   // sqrt = x^(1/2)
    } else {
        return nullptr;
    }
    if (!n_opt || !n_opt->ok() || !n_opt->is_exact()) return nullptr;
    const NumValue n = *n_opt;
    const NumValue n1 = n + num1();
    if (n1 == num0()) return app_var("log", ctx.var);   // n = -1 → log(x)
    return Expr::div(Expr::pow(Expr::variable(ctx.var), Expr::number(n1)),
                     Expr::number(n1));
}

// ∫ num/x^n dx: the denominator x^n makes this num · x^(-n), so the power rule
// applies at exponent -n. n = 1 is refused (1/x is the log family, inv_affine).
auto reciprocal_power(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs) return nullptr;
    if (e.lhs->op != Expr::Op::Number) return nullptr;
    const Expr& d = *e.rhs;
    if (d.op != Expr::Op::Pow || !d.lhs || !d.rhs) return nullptr;
    if (d.lhs->op != Expr::Op::Variable || std::string_view(d.lhs->name()) != ctx.var)
        return nullptr;
    auto n_opt = exponent_num(*d.rhs);
    if (!n_opt || !n_opt->ok() || !n_opt->is_exact()) return nullptr;
    const NumValue m = (num0() - *n_opt) + num1();          // -n + 1
    if (m == num0()) return nullptr;                        // n = 1 → 1/x → log
    auto pw = Expr::div(Expr::pow(Expr::variable(ctx.var), Expr::number(m)),
                        Expr::number(m));
    if (e.lhs->num() == num1()) return pw;
    return Expr::mul(Expr::number(e.lhs->num()), std::move(pw));
}

// ∫ e^x dx = e^x ;  ∫ sin(x) dx = -cos(x) ;  ∫ cos(x) dx = sin(x)
auto exp_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Apply) return nullptr;
    const auto& args = e.args();
    if (args.size() != 1 || !args[0]) return nullptr;
    const Expr& f = *args[0];
    if (f.op != Expr::Op::Variable || std::string_view(f.name()) != ctx.var)
        return nullptr;
    if (e.name() == "exp") return app1("exp", f);
    if (e.name() == "sin") return Expr::neg(app1("cos", f));
    if (e.name() == "cos") return app1("sin", f);
    return nullptr;
}

// ── recursive (linear) strategies — family expansion ──────────────────────────

// ∫ (-f) dx = -∫ f dx   (peel a unary minus so the inner family still fires;
// without this the residual of by-parts on x·sin(x) hits a bare Neg and dies)
auto neg_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Neg || !e.lhs) return nullptr;
    auto F = solve(*e.lhs, ctx);
    if (!F) return nullptr;
    return Expr::neg(std::move(F));
}

// ∫ (f ± g) dx = ∫f ± ∫g
auto linearity_sum(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Add && e.op != Expr::Op::Sub) return nullptr;
    if (!e.lhs || !e.rhs) return nullptr;
    auto F = solve(*e.lhs, ctx);
    auto G = solve(*e.rhs, ctx);
    if (!F || !G) return nullptr;
    return e.op == Expr::Op::Add ? Expr::add(std::move(F), std::move(G))
                                 : Expr::sub(std::move(F), std::move(G));
}

// ∫ c·f dx = c·∫f dx
auto linearity_scale(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Mul || !e.lhs || !e.rhs) return nullptr;
    const Expr* num_leaf = nullptr;
    const Expr* other    = nullptr;
    if (e.lhs->op == Expr::Op::Number)      { num_leaf = e.lhs.get(); other = e.rhs.get(); }
    else if (e.rhs->op == Expr::Op::Number) { num_leaf = e.rhs.get(); other = e.lhs.get(); }
    else return nullptr;
    if (other->op == Expr::Op::Number) return nullptr;
    auto F = solve(*other, ctx);
    if (!F) return nullptr;
    return Expr::mul(Expr::number(num_leaf->num()), std::move(F));
}

// ── affine-substitution strategies (inner == a·x + b, a ≠ 0) ──────────────────
// ∫ f(a·x+b) dx = F(a·x+b)/a — the chain-rule reversal, shared decomposition.

// ∫ n/(a·x+b) dx = n·log(a·x+b)/a   (n a numeric leaf; covers ∫1/x, ∫1/(ax+b))
auto inv_affine(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs) return nullptr;
    if (e.lhs->op != Expr::Op::Number) return nullptr;       // numeric numerator only
    auto a = affine_slope(*e.rhs, ctx.var);
    if (!a || *a == num0()) return nullptr;
    auto log_g = app1("log", *e.rhs);
    UExpr num_log = (e.lhs->num() == num1())
        ? std::move(log_g)
        : Expr::mul(Expr::number(e.lhs->num()), std::move(log_g));
    return div_slope(std::move(num_log), *a);
}

// ∫ e^(a·x+b) dx = e^(a·x+b)/a
auto affine_exp(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Apply || e.name() != "exp") return nullptr;
    const auto& args = e.args();
    if (args.size() != 1 || !args[0]) return nullptr;
    auto a = affine_slope(*args[0], ctx.var);
    if (!a || *a == num0()) return nullptr;
    return div_slope(app1("exp", *args[0]), *a);
}

// ∫ sin(a·x+b) dx = -cos(a·x+b)/a ;  ∫ cos(a·x+b) dx = sin(a·x+b)/a
auto affine_trig(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Apply) return nullptr;
    const bool is_sin = e.name() == "sin";
    const bool is_cos = e.name() == "cos";
    if (!is_sin && !is_cos) return nullptr;
    const auto& args = e.args();
    if (args.size() != 1 || !args[0]) return nullptr;
    auto a = affine_slope(*args[0], ctx.var);
    if (!a || *a == num0()) return nullptr;
    auto prim = app1(is_sin ? "cos" : "sin", *args[0]);
    if (is_sin) prim = Expr::neg(std::move(prim));
    return div_slope(std::move(prim), *a);
}

// ∫ (a·x+b)^n dx = (a·x+b)^(n+1) / (a·(n+1))   (n exact, n ≠ -1)
auto affine_pow(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Pow || !e.lhs || !e.rhs) return nullptr;
    if (e.rhs->op != Expr::Op::Number) return nullptr;
    auto a = affine_slope(*e.lhs, ctx.var);
    if (!a || *a == num0()) return nullptr;
    const NumValue n = e.rhs->num();
    if (!n.is_exact()) return nullptr;
    const NumValue n1 = n + num1();
    if (n1 == num0()) return nullptr;                        // n = -1: inv_affine
    const NumValue den = *a * n1;
    return Expr::div(Expr::pow(e.lhs->clone(), Expr::number(n1)), Expr::number(den));
}

// ── inverse-trig rules ────────────────────────────────────────────────────────

// ∫ 1/(1+x²) dx = atan(x)   (denominator 1 + x², in either addend order)
auto atan_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs) return nullptr;
    if (e.lhs->op != Expr::Op::Number || e.lhs->num() != num1()) return nullptr;
    const Expr& h = *e.rhs;
    if (h.op != Expr::Op::Add || !h.lhs || !h.rhs) return nullptr;
    auto is_sq  = [&](const Expr& p) {
        return p.op == Expr::Op::Pow && p.lhs && p.lhs->op == Expr::Op::Variable
            && std::string_view(p.lhs->name()) == ctx.var && p.rhs
            && p.rhs->op == Expr::Op::Number && p.rhs->num() == NumValue{std::int64_t{2}};
    };
    auto is_one = [&](const Expr& p) { return p.op == Expr::Op::Number && p.num() == num1(); };
    if (!((is_sq(*h.lhs) && is_one(*h.rhs)) || (is_one(*h.lhs) && is_sq(*h.rhs))))
        return nullptr;
    return app_var("atan", ctx.var);
}

// ∫ 1/sqrt(1-x²) dx = asin(x)
auto asin_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs) return nullptr;
    if (e.lhs->op != Expr::Op::Number || e.lhs->num() != num1()) return nullptr;
    const Expr& s = *e.rhs;
    if (s.op != Expr::Op::Apply || s.name() != "sqrt") return nullptr;
    const auto& sargs = s.args();
    if (sargs.size() != 1 || !sargs[0]) return nullptr;
    const Expr& h = *sargs[0];
    // h must be 1 - x²
    if (h.op != Expr::Op::Sub || !h.lhs || !h.rhs) return nullptr;
    const bool one_minus = h.lhs->op == Expr::Op::Number && h.lhs->num() == num1()
        && h.rhs->op == Expr::Op::Pow && h.rhs->lhs && h.rhs->lhs->op == Expr::Op::Variable
        && std::string_view(h.rhs->lhs->name()) == ctx.var && h.rhs->rhs
        && h.rhs->rhs->op == Expr::Op::Number && h.rhs->rhs->num() == NumValue{std::int64_t{2}};
    if (!one_minus) return nullptr;
    return app_var("asin", ctx.var);
}

// ── hyperbolic rules (inner == x) ─────────────────────────────────────────────
// ∫ sinh(x) = cosh(x) ;  ∫ cosh(x) = sinh(x) ;  ∫ tanh(x) = log(cosh(x))
auto hyperbolic_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Apply) return nullptr;
    const auto& args = e.args();
    if (args.size() != 1 || !args[0]) return nullptr;
    const Expr& f = *args[0];
    if (f.op != Expr::Op::Variable || std::string_view(f.name()) != ctx.var)
        return nullptr;
    if (e.name() == "sinh") return app1("cosh", f);
    if (e.name() == "cosh") return app1("sinh", f);
    if (e.name() == "tanh") {
        // log(cosh(x)): the inner application yields a UExpr, so build the outer
        // node by moving it into the argument vector (UExpr is move-only).
        std::vector<UExpr> a;
        a.push_back(app1("cosh", f));
        return Expr::apply("log", std::move(a));
    }
    return nullptr;
}

// ── single-factor transcendental antiderivatives (inner == x) ────────────────
// These are by-parts with u = f(x), v' = 1 (integral f = x·f − integral x·f'),
// but the residual x·f' is a fixed standard form, so each is written out directly
// and confirmed by the derivative oracle.

// ∫ log(x) dx = x·log(x) − x
auto log_self(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Apply || e.name() != "log") return nullptr;
    const auto& args = e.args();
    if (args.size() != 1 || !args[0]) return nullptr;
    const Expr& f = *args[0];
    if (f.op != Expr::Op::Variable || std::string_view(f.name()) != ctx.var)
        return nullptr;
    auto x_log_x = Expr::mul(Expr::variable(ctx.var), app1("log", f));
    return Expr::sub(std::move(x_log_x), Expr::variable(ctx.var));
}

// ∫ atan(x) = x·atan(x) − log(1+x²)/2
// ∫ asin(x) = x·asin(x) + sqrt(1−x²)
// ∫ acos(x) = x·acos(x) − sqrt(1−x²)
auto inverse_trig_self(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Apply) return nullptr;
    const bool is_atan = e.name() == "atan";
    const bool is_asin = e.name() == "asin";
    const bool is_acos = e.name() == "acos";
    if (!is_atan && !is_asin && !is_acos) return nullptr;
    const auto& args = e.args();
    if (args.size() != 1 || !args[0]) return nullptr;
    const Expr& f = *args[0];
    if (f.op != Expr::Op::Variable || std::string_view(f.name()) != ctx.var)
        return nullptr;
    auto x_f = Expr::mul(Expr::variable(ctx.var), app1(e.name(), f));   // x·f(x)
    if (is_atan) {
        auto x2       = Expr::pow(Expr::variable(ctx.var),
                                  Expr::number(NumValue{std::int64_t{2}}));
        auto one_plus = Expr::add(Expr::number(num1()), std::move(x2));  // 1+x²
        auto half     = Expr::div(app1("log", *one_plus),
                                  Expr::number(NumValue{std::int64_t{2}}));
        return Expr::sub(std::move(x_f), std::move(half));
    }
    auto x2       = Expr::pow(Expr::variable(ctx.var),
                              Expr::number(NumValue{std::int64_t{2}}));
    auto one_minus = Expr::sub(Expr::number(num1()), std::move(x2));     // 1−x²
    auto sqrt_term = app1("sqrt", *one_minus);
    return is_asin ? Expr::add(std::move(x_f), std::move(sqrt_term))     // asin: +
                   : Expr::sub(std::move(x_f), std::move(sqrt_term));    // acos: −
}

// ∫ tan(x) dx = −log(cos(x))
auto tan_self(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Apply || e.name() != "tan") return nullptr;
    const auto& args = e.args();
    if (args.size() != 1 || !args[0]) return nullptr;
    const Expr& f = *args[0];
    if (f.op != Expr::Op::Variable || std::string_view(f.name()) != ctx.var)
        return nullptr;
    std::vector<UExpr> a;
    a.push_back(app1("cos", f));                 // cos(x)
    return Expr::neg(Expr::apply("log", std::move(a)));   // −log(cos(x))
}

// ∫ cot(x) dx = log(sin(x))
auto cot_self(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Apply || e.name() != "cot") return nullptr;
    const auto& args = e.args();
    if (args.size() != 1 || !args[0]) return nullptr;
    const Expr& f = *args[0];
    if (f.op != Expr::Op::Variable || std::string_view(f.name()) != ctx.var)
        return nullptr;
    std::vector<UExpr> a;
    a.push_back(app1("sin", f));
    return Expr::apply("log", std::move(a));
}

// Is `e` the application name(var)? (var is the integration variable)
auto is_app_var(const Expr& e, std::string_view name, std::string_view var) -> bool {
    return e.op == Expr::Op::Apply && e.name() == name && e.args().size() == 1
        && e.args()[0] && e.args()[0]->op == Expr::Op::Variable
        && std::string_view(e.args()[0]->name()) == var;
}

// ∫ sec(x)² dx = tan(x) ;  ∫ csc(x)² dx = −cot(x)
auto trig_sq(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Pow || !e.lhs || !e.rhs) return nullptr;
    if (e.rhs->op != Expr::Op::Number || e.rhs->num() != NumValue{std::int64_t{2}})
        return nullptr;
    if (is_app_var(*e.lhs, "sec", ctx.var)) return app_var("tan", ctx.var);
    if (is_app_var(*e.lhs, "csc", ctx.var)) return Expr::neg(app_var("cot", ctx.var));
    return nullptr;
}

// ∫ sec(x)·tan(x) dx = sec(x) ;  ∫ csc(x)·cot(x) dx = −csc(x)  (factor order free)
auto trig_prod(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Mul || !e.lhs || !e.rhs) return nullptr;
    const Expr& a = *e.lhs;
    const Expr& b = *e.rhs;
    auto both = [&](std::string_view n1, std::string_view n2) {
        return (is_app_var(a, n1, ctx.var) && is_app_var(b, n2, ctx.var))
            || (is_app_var(a, n2, ctx.var) && is_app_var(b, n1, ctx.var));
    };
    if (both("sec", "tan")) return app_var("sec", ctx.var);
    if (both("csc", "cot")) return Expr::neg(app_var("csc", ctx.var));
    return nullptr;
}

// ── trig identities (power reduction & product) ──────────────────────────────
// ∫ sin²(x) dx = x/2 − sin(2x)/4 ;  ∫ cos²(x) dx = x/2 + sin(2x)/4
// (half-angle: sin² = (1−cos2x)/2, cos² = (1+cos2x)/2). The oracle reports
// these Unknown — the equality engine does not apply half-angle — which its
// criterion (!= NotEqual) accepts; the identities are standard, hand-checked.
auto trig_half_angle(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Pow || !e.lhs || !e.rhs) return nullptr;
    if (e.rhs->op != Expr::Op::Number || e.rhs->num() != NumValue{std::int64_t{2}})
        return nullptr;
    const bool is_sin = is_app_var(*e.lhs, "sin", ctx.var);
    if (!is_sin && !is_app_var(*e.lhs, "cos", ctx.var)) return nullptr;
    auto two_x = Expr::mul(Expr::number(NumValue{std::int64_t{2}}),
                           Expr::variable(ctx.var));                          // 2x
    auto sin2x_over4 = Expr::div(app1("sin", *two_x),
                                 Expr::number(NumValue{std::int64_t{4}}));    // sin(2x)/4
    auto x_over2 = Expr::div(Expr::variable(ctx.var),
                             Expr::number(NumValue{std::int64_t{2}}));        // x/2
    return is_sin ? Expr::sub(std::move(x_over2), std::move(sin2x_over4))     // sin²
                  : Expr::add(std::move(x_over2), std::move(sin2x_over4));    // cos²
}

// ∫ sin(x)·cos(x) dx = sin²(x)/2   (u = sin(x); factor order free)
auto trig_sin_cos(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Mul || !e.lhs || !e.rhs) return nullptr;
    const Expr& a = *e.lhs;
    const Expr& b = *e.rhs;
    if (!((is_app_var(a, "sin", ctx.var) && is_app_var(b, "cos", ctx.var)) ||
          (is_app_var(a, "cos", ctx.var) && is_app_var(b, "sin", ctx.var))))
        return nullptr;
    auto xv    = Expr::variable(ctx.var);
    auto sin_x = app1("sin", *xv);
    auto sq    = Expr::pow(std::move(sin_x), Expr::number(NumValue{std::int64_t{2}}));
    return Expr::div(std::move(sq), Expr::number(NumValue{std::int64_t{2}}));
}

// ── integration by parts (§3) ───────────────────────────────────────────────

// Is `e` a polynomial in var (built from var, numbers, +, -, *, and non-negative
// integer powers, with no transcendental function)? A polynomial factor is the
// `u` of by-parts: differentiating it yields something simpler, and the degree
// drops each round, so the recursion terminates.
auto is_polynomial(const Expr& e, std::string_view var) -> bool {
    switch (e.op) {
        case Expr::Op::Number:
        case Expr::Op::Variable:
            return true;
        case Expr::Op::Neg:
            return e.lhs && is_polynomial(*e.lhs, var);
        case Expr::Op::Add:
        case Expr::Op::Sub:
        case Expr::Op::Mul:
            return e.lhs && e.rhs && is_polynomial(*e.lhs, var)
                                   && is_polynomial(*e.rhs, var);
        case Expr::Op::Pow: {
            if (!e.lhs || !is_polynomial(*e.lhs, var)) return false;
            if (!e.rhs || e.rhs->op != Expr::Op::Number) return false;
            const auto n = e.rhs->num().as_int();
            return n && *n >= 0;
        }
        default:
            return false;   // Apply (exp/sin/…), Div, … are not polynomial
    }
}

// ∫ u·v' dx = u·v − ∫ u'·v dx, with u the polynomial factor (it differentiates
// to something simpler) and v' the transcendental factor (a known rule integrates
// it). Fires only on the clean polynomial × transcendental product; both-polynomial
// and both-transcendental products decline. The sub-integrals v and ∫u'·v recurse
// through solve(), bounded by the budget; a failure anywhere declines honestly.
auto by_parts(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Mul || !e.lhs || !e.rhs) return nullptr;
    const Expr *u = nullptr, *vp = nullptr;
    const bool lp = is_polynomial(*e.lhs, ctx.var);
    const bool rp = is_polynomial(*e.rhs, ctx.var);
    if (lp && !rp)      { u = e.lhs.get(); vp = e.rhs.get(); }
    else if (rp && !lp) { u = e.rhs.get(); vp = e.lhs.get(); }
    else return nullptr;

    auto v = solve(*vp, ctx);                       // v = ∫ v'
    if (!v) return nullptr;
    auto up = derivative(UExpr(u->clone()), ctx.var);   // u'
    if (!up) return nullptr;

    auto prod = Expr::mul(std::move(up), v->clone());   // u' · v
    auto residual = solve(*prod, ctx);                  // ∫ u'·v
    if (!residual) return nullptr;

    auto u_v = Expr::mul(UExpr(u->clone()), std::move(v));   // u · v
    return Expr::sub(std::move(u_v), std::move(residual));
}

// ── u-substitution (sketch): a SEARCH over candidate inner functions ─────────
// Recognizes  integral C·g'(x)·f(g(x)) dx = C·F(g(x))  (F' = f) — the
// chain-rule reversal, with a constant factor C. Candidates come from the
// composite / power nodes of a product integrand; each is tested by checking
// the other factor is C·g' for some constant C (the quotient gfac/g' must
// simplify to a Number), and F(g) is built directly for the families we can
// antidifferentiate. Try/fail/next over the candidates, bounded by the budget —
// "ate esgotar as opcoes de u". Generalizing (deeper candidate scans, arbitrary
// f via substitute+re-integrate) is future work.

// F(g) for a recognized family f, or null when the family is not (yet) handled.
auto anti_in_u(std::string_view fam, const Expr& g, const NumValue* n) -> UExpr {
    if (fam == "exp") return app1("exp", g);
    if (fam == "sin") return Expr::neg(app1("cos", g));
    if (fam == "cos") return app1("sin", g);
    NumValue e;
    if (fam == "sqrt")     e = NumValue{std::int64_t{1}} / NumValue{std::int64_t{2}};
    else if (fam == "pow") e = *n;
    else return nullptr;
    const NumValue e1 = e + NumValue{std::int64_t{1}};
    if (e1 == NumValue{std::int64_t{0}}) return app1("log", g);   // n = -1 → log(g)
    return Expr::div(Expr::pow(g.clone(), Expr::number(e1)), Expr::number(e1));
}

auto u_subst(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Mul || !e.lhs || !e.rhs) return nullptr;
    // Search: try each factor as the composite f(g); the other must be g'.
    for (int side = 0; side < 2; ++side) {
        const Expr& fnode = side == 0 ? *e.rhs : *e.lhs;   // candidate f(g)
        const Expr& gfac  = side == 0 ? *e.lhs : *e.rhs;   // must be C·g'
        std::string_view fam;
        const Expr* g = nullptr;
        NumValue n;
        bool is_pow = false;
        if (fnode.op == Expr::Op::Apply) {
            const auto& a = fnode.args();
            if (a.size() != 1 || !a[0]) continue;
            fam = fnode.name();
            g = a[0].get();
        } else if (fnode.op == Expr::Op::Pow && fnode.lhs && fnode.rhs) {
            // exponent_num folds the parser's unfolded forms (Neg, Number/Number
            // Div), so x^(-1) and x^(3/2) are readable too — the -1 case feeds
            // anti_in_u's log family.
            auto nv = exponent_num(*fnode.rhs);
            if (!nv || !nv->ok() || !nv->is_exact()) continue;
            fam = "pow"; is_pow = true;
            g = fnode.lhs.get();
            n = *nv;
        } else {
            continue;
        }
        if (fam != "sqrt" && fam != "exp" && fam != "sin" && fam != "cos" && !is_pow)
            continue;
        auto gp = derivative(UExpr(g->clone()), ctx.var);   // g'
        if (!gp) continue;
        // The other factor must be a constant multiple of g': gfac = C·g'.
        NumValue C{std::int64_t{1}};
        if (!structurally_equal(*gp, gfac)) {
            auto q = simplify(Expr::div(UExpr(gfac.clone()), std::move(gp)));
            if (!q || q->op != Expr::Op::Number) continue;   // not a constant ratio
            C = q->num();
        }
        auto F = anti_in_u(fam, *g, is_pow ? &n : nullptr);
        if (!F) continue;
        if (C == NumValue{std::int64_t{1}}) return F;
        return Expr::mul(Expr::number(C), std::move(F));
    }
    return nullptr;
}

// ── u-substitution over quotients (Phase 1: division + inverse-trig/log) ─────
// integral C·g'(x)/d(g(x)) dx = C·G(g(x)), where d is one of the denominator
// shapes we can antidifferentiate directly:
//
//   g            -> log(g)        (d(u) = u)
//   1 + g²       -> atan(g)
//   sqrt(1−g²)   -> asin(g)
//   sqrt(1+g²)   -> asinh(g)
//
// The numerator must be a constant multiple of g' (the same quotient test
// u_subst uses on products); a non-constant ratio is an honest refusal. The
// whole denominator is also tried as g itself, so e.g. 3x²/(1+x³) → log(1+x³)
// needs no shape pattern at all.
auto u_quotient(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs) return nullptr;
    const Expr& num = *e.lhs;
    const Expr& den = *e.rhs;

    auto is_one = [](const Expr& p) {
        return p.op == Expr::Op::Number && p.num() == num1();
    };
    // A Pow(p, 2) node contributes its base as the inner function g.
    auto square_base = [](const Expr& p) -> const Expr* {
        if (p.op == Expr::Op::Pow && p.lhs && p.rhs
            && p.rhs->op == Expr::Op::Number
            && p.rhs->num() == NumValue{std::int64_t{2}})
            return p.lhs.get();
        return nullptr;
    };

    // Candidates: {family id, inner g}. Kind 0 = log with g being the
    // denominator itself; kinds 1–3 pull g out of the structured denominator.
    std::vector<std::pair<int, const Expr*>> cands{{0, &den}};
    if (den.op == Expr::Op::Add && den.lhs && den.rhs) {
        if (is_one(*den.lhs)) if (auto b = square_base(*den.rhs)) cands.emplace_back(1, b);
        if (is_one(*den.rhs)) if (auto b = square_base(*den.lhs)) cands.emplace_back(1, b);
    }
    if (den.op == Expr::Op::Apply && den.name() == "sqrt"
        && den.args().size() == 1 && den.args()[0]) {
        const Expr& h = *den.args()[0];
        if (h.op == Expr::Op::Sub && h.lhs && h.rhs && is_one(*h.lhs))
            if (auto b = square_base(*h.rhs)) cands.emplace_back(2, b);   // sqrt(1−g²)
        if (h.op == Expr::Op::Add && h.lhs && h.rhs && is_one(*h.lhs))
            if (auto b = square_base(*h.rhs)) cands.emplace_back(3, b);   // sqrt(1+g²)
    }

    for (const auto& [kind, g] : cands) {
        auto gp = derivative(UExpr(g->clone()), ctx.var);   // g'
        if (!gp) continue;
        if (gp->op == Expr::Op::Number && gp->num() == num0()) continue;   // g constant
        NumValue C{std::int64_t{1}};
        if (!structurally_equal(*gp, num)) {
            auto q = simplify(Expr::div(UExpr(num.clone()), std::move(gp)));
            if (!q || q->op != Expr::Op::Number || !q->num().is_exact())
                continue;                                   // not a constant ratio
            C = q->num();
        }
        std::string_view fn = kind == 0 ? "log" : kind == 1 ? "atan"
                             : kind == 2 ? "asin" : "asinh";
        std::vector<UExpr> arg;
        arg.push_back(g->clone());
        UExpr prim = Expr::apply(fn, std::move(arg));
        if (C == NumValue{std::int64_t{1}}) return prim;
        return Expr::mul(Expr::number(C), std::move(prim));
    }
    return nullptr;
}

// ── the first_of combinator: a fold over the callback table ──────────────────
auto solve(const Expr& e, Context& ctx) -> UExpr {
    static const Strategy table[] = {
        &const_rule,
        &neg_rule,
        &linearity_sum,
        &linearity_scale,
        // u_subst before by_parts: a product that is exactly g'(x)·f(g(x)) is the
        // chain-rule reversal, handled directly here; by_parts would only fail on
        // it (the transcendental factor alone is not integrable) and waste firings.
        &u_subst,
        &u_quotient,
        // by_parts sits right after the linear strategies: it is the only rule
        // that fires on a polynomial x transcendental product (linearity already
        // took Mul(Number, f)), and putting it early keeps the recursive
        // by-parts firing count low instead of paying the whole table per level.
        &by_parts,
        &power_rule,
        &exp_rule,
        &inv_affine,
        &reciprocal_power,
        &affine_exp,
        &affine_trig,
        &affine_pow,
        &atan_rule,
        &asin_rule,
        &hyperbolic_rule,
        &log_self,
        &inverse_trig_self,
        &tan_self,
        &cot_self,
        &trig_sq,
        &trig_prod,
        &trig_half_angle,
        &trig_sin_cos,
    };
    for (Strategy s : table) {
        if (ctx.budget <= 0) { ctx.ran_out = true; return nullptr; }
        --ctx.budget;
        if (auto r = s(e, ctx)) return r;   // callback
    }
    return nullptr;
}

// ── verification (§14): the project's derivative oracle ───────────────────────
// Differentiate the candidate, simplify both sides, and compare. Equal is a
// proof; Unknown (the equality engine could not decide) is accepted — the same
// criterion the integration test-suite uses (deriv_matches) — and only NotEqual
// (a proven mismatch) fails. A failed check leaves verified=false; it never
// fabricates a confirmation.
auto confirmed(const UExpr& F, const Expr& integrand, std::string_view var) -> bool {
    auto df = derivative(UExpr(F->clone()), var);
    if (!df) return false;
    auto sd = simplify(std::move(df));
    auto si = simplify(UExpr(integrand.clone()));
    if (!sd || !si) return false;
    if (structurally_equal(*sd, *si)) return true;
    EqualityOptions opts;
    opts.domain_policy = DomainPolicy::CommonDomain;
    return equals(*sd, *si, opts).status != EqualityStatus::NotEqual;
}

} // namespace

auto integrate(const Expr& integrand, std::string_view variable, int budget) -> Result {
    Result res;
    Context ctx{variable, budget, false};
    auto F = solve(integrand, ctx);
    res.firings = budget - ctx.budget;
    if (!F) {
        res.status = ctx.ran_out ? Status::ResourceLimit : Status::Unevaluated;
        return res;
    }
    res.status         = Status::Success;
    res.verified       = confirmed(F, integrand, variable);
    res.antiderivative = std::move(F);
    return res;
}

} // namespace algebra::engine