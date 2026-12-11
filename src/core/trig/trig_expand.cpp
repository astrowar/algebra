// ── Definitions for <algebra/trig_expand.hpp> (compiled once, not per TU)─────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/trig/trig_expand.hpp>

#include <functional>
#include <memory>
#include <vector>
#include <algebra/funclib/funclib.hpp>

namespace algebra::detail::trig_rewrite {
namespace fl = algebra::funclib;


auto collect_mul_factors_x(const Expr& n, std::vector<const Expr*>& out)
    -> void {
    if (n.op == Expr::Op::Mul && n.lhs && n.rhs) {
        collect_mul_factors_x(*n.lhs, out);
        collect_mul_factors_x(*n.rhs, out);
    } else {
        out.push_back(&n);
    }
}

auto is_number_x(const Expr& e, std::int64_t v) -> bool {
    return e.op == Expr::Op::Number && e.num() == NumValue{v};
}

auto is_two_times(const Expr& arg, const Expr** u) -> bool {
    using E = Expr;
    std::vector<const E*> factors;
    collect_mul_factors_x(arg, factors);
    const E* two = nullptr;
    const E* rest = nullptr;
    for (const E* f : factors) {
        if (is_number_x(*f, 1)) continue;
        if (is_number_x(*f, 2)) { if (two) return false; two = f; continue; }
        if (f->op == E::Op::Number) return false;
        if (rest) return false;
        rest = f;
    }
    if (!two || !rest) return false;
    *u = rest;
    return true;
}
}  // namespace algebra::detail::trig_rewrite

namespace algebra {

namespace fl = algebra::funclib;

auto trig_expand(UExpr e) -> UExpr {
    namespace T = detail::trig_rewrite;
    using E = Expr;
    auto one = [](UExpr a) {
        std::vector<UExpr> v;
        v.push_back(std::move(a));
        return v;
    };
    std::function<void(UExpr&)> rec =
        [&](UExpr& n) {
            if (n->lhs) rec(n->lhs);
            if (n->rhs) rec(n->rhs);
            for (auto& a : n->args()) rec(a);
            if (n->op != E::Op::Apply || n->args().size() != 1) return;
            const auto& arg = *n->args()[0];

            // Angle addition: sin(a+b) → sin(a)*cos(b) + cos(a)*sin(b)
            if ((fl::kind_of(n->sym_id()) == fl::Kind::Sin || fl::kind_of(n->sym_id()) == fl::Kind::Cos || fl::kind_of(n->sym_id()) == fl::Kind::Tan)
                && arg.op == E::Op::Add) {
                auto a1 = arg.lhs->clone();
                auto a2 = arg.rhs->clone();
                if (fl::kind_of(n->sym_id()) == fl::Kind::Sin) {
                    auto t1 = E::mul(E::apply(fl::name_of(fl::Kind::Sin), one(a1->clone())),
                                     E::apply(fl::name_of(fl::Kind::Cos), one(a2->clone())));
                    auto t2 = E::mul(E::apply(fl::name_of(fl::Kind::Cos), one(std::move(a1))),
                                     E::apply(fl::name_of(fl::Kind::Sin), one(std::move(a2))));
                    n = E::add(std::move(t1), std::move(t2));
                } else if (fl::kind_of(n->sym_id()) == fl::Kind::Cos) {
                    auto t1 = E::mul(E::apply(fl::name_of(fl::Kind::Cos), one(a1->clone())),
                                     E::apply(fl::name_of(fl::Kind::Cos), one(a2->clone())));
                    auto t2 = E::mul(E::apply(fl::name_of(fl::Kind::Sin), one(std::move(a1))),
                                     E::apply(fl::name_of(fl::Kind::Sin), one(std::move(a2))));
                    n = E::sub(std::move(t1), std::move(t2));
                } else {  // tan
                    auto num = E::add(E::apply(fl::name_of(fl::Kind::Tan), one(a1->clone())),
                                       E::apply(fl::name_of(fl::Kind::Tan), one(a2->clone())));
                    auto den = E::sub(E::number(NumValue{std::int64_t{1}}),
                                     E::mul(E::apply(fl::name_of(fl::Kind::Tan), one(std::move(a1))),
                                           E::apply(fl::name_of(fl::Kind::Tan), one(std::move(a2)))));
                    n = E::div(std::move(num), std::move(den));
                }
                return;
            }

            // Double-angle: sin(2u) → 2*sin(u)*cos(u), etc.
            const E* u = nullptr;
            if (!T::is_two_times(arg, &u)) return;
            if (fl::kind_of(n->sym_id()) == fl::Kind::Sin) {
                // Left-leaning so the printer emits "2 * sin(x) * cos(x)"
                // (a composite right-hand factor would get parentheses).
                n = E::mul(E::mul(E::number(NumValue{std::int64_t{2}}),
                                  E::apply(fl::name_of(fl::Kind::Sin), one(u->clone()))),
                          E::apply(fl::name_of(fl::Kind::Cos), one(u->clone())));
            } else if (fl::kind_of(n->sym_id()) == fl::Kind::Cos) {
                n = E::sub(E::pow(E::apply(fl::name_of(fl::Kind::Cos), one(u->clone())),
                                 E::number(NumValue{std::int64_t{2}})),
                          E::pow(E::apply(fl::name_of(fl::Kind::Sin), one(u->clone())),
                                 E::number(NumValue{std::int64_t{2}})));
            } else if (fl::kind_of(n->sym_id()) == fl::Kind::Tan) {
                n = E::div(E::mul(E::number(NumValue{std::int64_t{2}}),
                                 E::apply(fl::name_of(fl::Kind::Tan), one(u->clone()))),
                          E::sub(E::number(NumValue{std::int64_t{1}}),
                                 E::pow(E::apply(fl::name_of(fl::Kind::Tan), one(u->clone())),
                                       E::number(NumValue{std::int64_t{2}}))));
            }
        };
    rec(e);
    return e;
}
}  // namespace algebra
