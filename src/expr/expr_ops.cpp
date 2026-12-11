// ── Definitions for <algebra/expr/expr.hpp> (compiled once, not per TU) ─────────
// The header keeps the tree SHAPE and the trivial accessors; everything with a
// body long enough to matter lives here, so every TU that includes expr.hpp pays
// for declarations only (TODO_PRIORITARIO.md hygiene: thin public surface, fat
// implementation compiled once). Refusal contract unchanged: factories return a
// null UExpr rather than fabricating a node.
#include <algebra/core/text_sink.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/expr/expr_print.hpp>

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

namespace algebra {

// ── Accessors (bodies here so includers of expr.hpp pay declarations only) ─────

NumValue& Expr::num() {
    if (!extra) extra = std::make_unique<Extra>();
    return extra->num;
}

const NumValue& Expr::num() const {
    static const NumValue empty_num{};
    return extra ? extra->num : empty_num;
}

auto Expr::sym_id() const -> SymbolId { return extra ? extra->sym : kNoSymbol; }

auto Expr::name() const -> std::string_view { return name_of(sym_id()); }

std::vector<UExpr>& Expr::args() {
    if (!extra) extra = std::make_unique<Extra>();
    return extra->args;
}

const std::vector<UExpr>& Expr::args() const {
    static const std::vector<UExpr> empty_args;
    return extra ? extra->args : empty_args;
}

// Destruction is iterative on purpose. The implicit member-wise destructor
// would chain one frame per level through unique_ptr<Expr>, so releasing a
// deep tree (a 20 000-level expression parsed from an untrusted string)
// overflows the stack while freeing it. Here the children are detached into
// a worklist and each node is destroyed with its child pointers already
// null, so the recursion never goes deeper than one frame.
Expr::~Expr() {
    std::vector<UExpr> pending;
    pending.push_back(std::move(lhs));
    pending.push_back(std::move(rhs));
    if (extra) for (auto& a : extra->args) pending.push_back(std::move(a));
    while (!pending.empty()) {
        UExpr top = std::move(pending.back());
        pending.pop_back();
        if (!top) continue;
        pending.push_back(std::move(top->lhs));
        pending.push_back(std::move(top->rhs));
        if (top->extra) for (auto& a : top->extra->args) pending.push_back(std::move(a));
    }
}

// ── Factories ──────────────────────────────────────────────────────────────────

auto Expr::number(NumValue v) -> UExpr {
    auto e = std::make_unique<Expr>();
    e->op = Op::Number;
    e->extra = std::make_unique<Extra>();
    e->num() = v;   // NumValue is trivially copyable: no move to be had
    return e;
}

auto Expr::number_int(std::int64_t v) -> UExpr { return number(NumValue{v}); }
auto Expr::number_rational(Rational v) -> UExpr { return number(NumValue{v}); }
auto Expr::number_real(double v) -> UExpr { return number(NumValue{v}); }

auto Expr::shell(const Expr& n) -> UExpr {
    auto e = std::make_unique<Expr>();
    e->op = n.op;
    if (n.extra) {
        e->extra = std::make_unique<Extra>();
        e->extra->num = n.extra->num;
        e->extra->sym = n.extra->sym;
    }
    return e;
}

auto Expr::variable(std::string_view n) -> UExpr {
    auto e  = std::make_unique<Expr>();
    e->op   = Op::Variable;
    e->extra = std::make_unique<Extra>();
    e->extra->sym = intern_name(n);
    if (e->extra->sym == kNoSymbol)
        return nullptr;
    return e;
}

auto Expr::neg(UExpr operand) -> UExpr {
    auto e     = std::make_unique<Expr>();
    e->op  = Op::Neg;
    e->lhs = std::move(operand);
    return e;
}

auto Expr::add(UExpr l, UExpr r) -> UExpr {
    auto e     = std::make_unique<Expr>();
    e->op  = Op::Add;
    e->lhs = std::move(l);
    e->rhs = std::move(r);
    return e;
}

auto Expr::sub(UExpr l, UExpr r) -> UExpr {
    auto e     = std::make_unique<Expr>();
    e->op  = Op::Sub;
    e->lhs = std::move(l);
    e->rhs = std::move(r);
    return e;
}

auto Expr::mul(UExpr l, UExpr r) -> UExpr {
    auto e     = std::make_unique<Expr>();
    e->op  = Op::Mul;
    e->lhs = std::move(l);
    e->rhs = std::move(r);
    return e;
}

auto Expr::div(UExpr l, UExpr r) -> UExpr {
    auto e     = std::make_unique<Expr>();
    e->op  = Op::Div;
    e->lhs = std::move(l);
    e->rhs = std::move(r);
    return e;
}

auto Expr::pow(UExpr base, UExpr exp) -> UExpr {
    auto e     = std::make_unique<Expr>();
    e->op  = Op::Pow;
    e->lhs = std::move(base);
    e->rhs = std::move(exp);
    return e;
}

auto Expr::apply(std::string_view name, std::vector<UExpr> a) -> UExpr {
    auto e     = std::make_unique<Expr>();
    e->op   = Op::Apply;
    e->extra = std::make_unique<Extra>();
    e->extra->sym = intern_name(name);
    if (e->extra->sym == kNoSymbol)
        return nullptr;
    if (!e->adopt_children(std::move(a)))
        return nullptr;   // arity ceiling refused: honest null, not a partial node
    return e;
}

auto Expr::adopt_children(std::vector<UExpr>&& children) -> bool {
    if (!extra) extra = std::make_unique<Extra>();
    // Element-wise transfer: identical cost to a container-wide move-assign,
    // but backend-agnostic. With the current std::vector storage push_back
    // cannot fail (bad_alloc is an environment failure); when the children
    // list moves to a bounded/pool backend THIS loop becomes the single
    // place that turns capacity overflow into an honest refusal.
    for (auto& c : children)
        extra->args.push_back(std::move(c));
    return true;
}

auto Expr::app1(std::string_view name, UExpr a) -> UExpr {
    std::vector<UExpr> v;
    v.push_back(std::move(a));
    return apply(name, std::move(v));
}

// ── Evaluation / printing ──────────────────────────────────────────────────────

auto Expr::evaluate() const -> NumValue {
    return detail::expr::evaluate_impl(*this, nullptr, /*numeric_mode=*/false);
}

auto N(const Expr& e) -> NumValue {
    return detail::expr::evaluate_impl(e, nullptr, /*numeric_mode=*/true);
}

auto Expr::print() const -> std::string {
    detail::text::Sink os;
    detail::expr::print_into_impl(os, *this, 0, 0, -1);
    return os.str();
}

auto Expr::short_print(int max_depth) const -> std::string {
    detail::text::Sink os;
    detail::expr::print_into_impl(os, *this, 0, 0, max_depth);
    return os.str();
}

}  // namespace algebra
