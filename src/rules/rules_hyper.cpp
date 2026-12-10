// ── Hyperbolic rule family (see include/algebra/rules/rules.hpp) ──────────────
// Knot values and the full odd/even reflection set for sinh/cosh/tanh/asinh/
// acosh/atanh. Moved verbatim from fold_elementary at the family split — the
// hyperbolics carry no branch cuts, so unlike the inverse-trig pair they reflect
// everywhere their definitions hold.
#include <algebra/rules/rules.hpp>

#include <algebra/funclib/funclib.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::rules {
namespace {
using E = Expr;
namespace fl = algebra::funclib;

auto apply1(std::string_view fn, UExpr a) -> UExpr {
    std::vector<UExpr> v;
    v.push_back(std::move(a));
    return E::apply(fn, std::move(v));
}
} // namespace

auto hyper_fold(const Expr& node, const Expr& arg) -> std::optional<UExpr> {
    const auto k = fl::kind_of(node.name());

    if (arg.is_zero()) {
        switch (k) {
        case fl::Kind::Sinh: case fl::Kind::Tanh:
        case fl::Kind::Asinh: case fl::Kind::Atanh:
            return E::number_int(0);
        case fl::Kind::Cosh:
            return E::number_int(1);
        default: break;
        }
    }
    if (arg.is_one()) {
        if (k == fl::Kind::Acosh) return E::number_int(0);
    }
    // Odd/even reflection (SF-01..03 hyperbolic analogues): sinh/tanh/asinh/
    // atanh are odd, cosh even — asin/atan-style restrictions do not exist here.
    if (arg.op == E::Op::Neg) {
        switch (k) {
        case fl::Kind::Sinh: case fl::Kind::Tanh:
        case fl::Kind::Asinh: case fl::Kind::Atanh:
            return E::neg(apply1(node.name(), arg.lhs->clone()));
        case fl::Kind::Cosh:
            return apply1(node.name(), arg.lhs->clone());
        default: break;
        }
    }
    return std::nullopt;
}

}  // namespace algebra::detail::rules