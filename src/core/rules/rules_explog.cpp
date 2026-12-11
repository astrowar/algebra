// ── Exponential/logarithm rule family (see include/algebra/rules/rules.hpp) ───
// The exp/log inverse pair and their knots: exp(0)=1, log(1)=0, log(e)=1 and
// the value-level folds log(exp u)=u / exp(log u)=u (SF-07/08). Moved verbatim
// from fold_elementary at the family split — the u>0 restriction of exp(log u)
// travels with the original tree's domain, this rule is value-level.
#include "core/rules/rules.hpp"

#include <algebra/funclib/funclib.hpp>

namespace algebra::detail::rules {
namespace {
using E = Expr;
namespace fl = algebra::funclib;
} // namespace

auto explog_fold(const Expr& node, const Expr& arg) -> std::optional<UExpr> {
    const auto k = fl::kind_of(node.sym_id());

    if (expr_is_zero(arg)) {
        if (k == fl::Kind::Exp) return E::number_int(1);
    }
    if (expr_is_one(arg)) {
        if (k == fl::Kind::Log) return E::number_int(0);
    }
    // log(e) → 1 (e is the reserved constant Variable).
    if (k == fl::Kind::Log && expr_is_var(arg, "e")) return E::number_int(1);
    // Inverse folds (SF-07/08).
    if (arg.op == E::Op::Apply && arg.args().size() == 1) {
        const auto inner_k = fl::kind_of(arg.sym_id());
        if (k == fl::Kind::Log && inner_k == fl::Kind::Exp) return arg.args()[0]->clone();
        if (k == fl::Kind::Exp && inner_k == fl::Kind::Log) return arg.args()[0]->clone();
    }
    return std::nullopt;
}

}  // namespace algebra::detail::rules