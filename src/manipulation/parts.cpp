// ── Definitions for <algebra/manipulation/parts.hpp> (compiled once) ────────
#include <algebra/manipulation/parts.hpp>

#include <cstdint>
#include <limits>
#include <stdexcept>

namespace algebra {

auto numerator(const Expr& e) -> UExpr {
    using E = Expr;
    if (e.op == E::Op::Div) {
        return numerator(*e.lhs);
    }
    if (auto p = detail::expr::as_int_power(e); p && *p < 0) return E::number_int(1);
    if (e.op == E::Op::Mul) {
        auto l = numerator(*e.lhs);
        auto r = numerator(*e.rhs);
        bool l_one = l->op == E::Op::Number && l->num == NumValue{std::int64_t{1}};
        bool r_one = r->op == Expr::Op::Number && r->num == NumValue{std::int64_t{1}};
        if (l_one && r_one) return E::number_int(1);
        if (l_one) return r;
        if (r_one) return l;
        return E::mul(std::move(l), std::move(r));
    }
    if (e.op == E::Op::Neg) {
        return E::neg(numerator(*e.lhs));
    }
    return e.clone();
}

auto denominator(const Expr& e) -> UExpr {
    using E = Expr;
    if (e.op == E::Op::Div) {
        auto l_den = denominator(*e.lhs);
        if (l_den->op == E::Op::Number && l_den->num == NumValue{std::int64_t{1}}) {
            return e.rhs->clone();
        }
        return E::mul(std::move(l_den), e.rhs->clone());
    }
    if (auto p = detail::expr::as_int_power(e); p && *p < 0) {
        // x^INT64_MIN has no positive exponent to move down: negating it would
        // overflow. The whole node is the denominator, which is also the answer.
        if (*p == std::numeric_limits<std::int64_t>::min()) return e.clone();
        if (*p == -1) return e.lhs->clone();
        return E::pow(e.lhs->clone(), E::number_int(-*p));
    }
    if (e.op == E::Op::Mul) {
        auto l = denominator(*e.lhs);
        auto r = denominator(*e.rhs);
        bool l_one = l->op == E::Op::Number && l->num == NumValue{std::int64_t{1}};
        bool r_one = r->op == Expr::Op::Number && r->num == NumValue{std::int64_t{1}};
        if (l_one && r_one) return E::number_int(1);
        if (l_one) return r;
        if (r_one) return l;
        return E::mul(std::move(l), std::move(r));
    }
    if (e.op == E::Op::Neg) {
        return denominator(*e.lhs);
    }
    return E::number_int(1);
}

auto part(const Expr& e, std::size_t n) -> UExpr {
    using E = Expr;
    if (e.op == E::Op::Apply) {
        if (n < e.args.size()) return e.args[n]->clone();
        throw std::out_of_range("Part index out of range for Apply");
    }
    if (e.op == E::Op::Neg) {
        if (n == 0 && e.lhs) return e.lhs->clone();
        throw std::out_of_range("Part index out of range for Neg");
    }
    if (e.op == E::Op::Number || e.op == E::Op::Variable) {
        throw std::out_of_range("Part index out of range for leaf node");
    }
    // Binary ops
    if (n == 0 && e.lhs) return e.lhs->clone();
    if (n == 1 && e.rhs) return e.rhs->clone();
    throw std::out_of_range("Part index out of range for binary operator");
}

}  // namespace algebra
