// ── Hyperbolic rule family (see include/algebra/rules/rules.hpp) ──────────────
// Knot values and the full odd/even reflection set for sinh/cosh/tanh/asinh/
// acosh/atanh. Moved verbatim from fold_elementary at the family split — the
// hyperbolics carry no branch cuts, so unlike the inverse-trig pair they reflect
// everywhere their definitions hold.
#include "core/rules/rules.hpp"

#include <algebra/funclib/funclib.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::rules {
namespace {
using E = Expr;
namespace fl = algebra::funclib;

} // namespace

auto hyper_fold(const Expr& node, const Expr& arg) -> std::optional<UExpr> {
    const auto k = fl::kind_of(node.sym_id());

    if (expr_is_zero(arg)) {
        switch (k) {
        case fl::Kind::Sinh: case fl::Kind::Tanh:
        case fl::Kind::Asinh: case fl::Kind::Atanh:
            return E::number_int(0);
        case fl::Kind::Cosh:
            return E::number_int(1);
        default: break;
        }
    }
    if (expr_is_one(arg)) {
        if (k == fl::Kind::Acosh) return E::number_int(0);
    }
    // Odd/even reflection (SF-01..03 hyperbolic analogues): sinh/tanh/asinh/
    // atanh are odd, cosh even — asin/atan-style restrictions do not exist here.
    if (arg.op == E::Op::Neg) {
        switch (k) {
        case fl::Kind::Sinh: case fl::Kind::Tanh:
        case fl::Kind::Asinh: case fl::Kind::Atanh:
            return E::neg(E::app1(node.name(), arg.lhs->clone()));
        case fl::Kind::Cosh:
            return E::app1(node.name(), arg.lhs->clone());
        default: break;
        }
    }
    return std::nullopt;
}

}  // namespace algebra::detail::rules