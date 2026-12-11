// ── Trigonometric rule family (see include/algebra/rules/rules.hpp) ───────────
// Knot values, π-multiple folds (SF-14) and the domain-safe reflection subset
// for sin/cos/tan/cot/sec/csc/asin/acos/atan. The bodies below are the ones
// fold_elementary carried before the family split — moved, not rewritten.
#include "core/rules/rules.hpp"

#include <algebra/funclib/funclib.hpp>
#include <algebra/simplify/simplify_pi.hpp>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::rules {
namespace {
using E = Expr;
namespace fl = algebra::funclib;
namespace sp = algebra::detail::simplify;

auto half_pi() -> UExpr { return E::div(E::variable(const_name(MathConst::Pi)), E::number_int(2)); }
} // namespace

auto trig_fold(const Expr& node, const Expr& arg) -> std::optional<UExpr> {
    const auto k = fl::kind_of(node.sym_id());

    // Exact values at 0. The zero set is the ODD registry kinds minus the poles
    // (cot/csc blow up at 0): enumerated explicitly, never derived from parity —
    // parity is knowledge, licence comes from the rule.
    if (expr_is_zero(arg)) {
        switch (k) {
        case fl::Kind::Sin: case fl::Kind::Tan:
        case fl::Kind::Asin: case fl::Kind::Atan:
            return E::number_int(0);
        case fl::Kind::Cos:
            return E::number_int(1);
        case fl::Kind::Acos: return half_pi();
        default: break;
        }
    }
    // Exact values at ±1.
    if (expr_is_one(arg)) {
        switch (k) {
        case fl::Kind::Acos:
            return E::number_int(0);
        case fl::Kind::Asin: return half_pi();
        default: break;
        }
    }
    if (expr_is_neg_one(arg)) {
        switch (k) {
        case fl::Kind::Acos: return E::variable(const_name(MathConst::Pi));
        case fl::Kind::Asin: return E::neg(half_pi());
        default: break;
        }
    }
    // Exact π multiples (SF-14): sin(pi/2) → 1, cos(pi) → -1, tan(pi) → 0.
    if (k == fl::Kind::Sin || k == fl::Kind::Cos || k == fl::Kind::Tan) {
        if (auto m = sp::match_pi_multiple(arg)) {
            std::optional<std::int64_t> v;
            if (k == fl::Kind::Sin)      v = sp::sin_pi_multiple(*m);
            else if (k == fl::Kind::Cos) v = sp::cos_pi_multiple(*m);
            else                         v = sp::tan_pi_multiple(*m);
            if (v) return E::number_int(*v);
            return std::nullopt;   // k·pi outside the table: keep as-is
        }
    }
    // Reflection (SF-01..03). Deliberately the registry parity MINUS asin/atan:
    // their reflection rules are domain-restricted and pinned unchanged by the
    // suite — subsets win.
    if (arg.op == E::Op::Neg) {
        switch (k) {
        case fl::Kind::Sin: case fl::Kind::Tan:
            return E::neg(E::app1(node.name(), arg.lhs->clone()));
        case fl::Kind::Cos:
            return E::app1(node.name(), arg.lhs->clone());
        default: break;
        }
    }
    return std::nullopt;
}

}  // namespace algebra::detail::rules