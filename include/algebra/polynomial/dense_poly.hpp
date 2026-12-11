#pragma once
#include <algebra/expr/expr.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra::detail::polynomial {

// Dense univariate polynomial over Q: coeffs[i] is the exact coefficient of var^i.
// Guarantees minimal memory footprint (1 contiguous vector of Rational) and
// instant term cancellation during polynomial matrix operations.
class DensePoly {
public:
    std::string var;
    std::vector<Rational> coeffs; // coeffs[i] * var^i

    DensePoly() : coeffs{Rational{0}} {}
    DensePoly(std::string_view v, Rational c0) : var(v), coeffs{c0} { normalize(); }
    DensePoly(std::string_view v, std::vector<Rational> c) : var(v), coeffs(std::move(c)) { normalize(); }

    void normalize() {
        while (coeffs.size() > 1 && coeffs.back() == Rational{0}) {
            coeffs.pop_back();
        }
        if (coeffs.empty()) coeffs.push_back(Rational{0});
    }

    [[nodiscard]] bool is_zero() const {
        return coeffs.size() == 1 && coeffs[0] == Rational{0};
    }

    [[nodiscard]] std::int64_t degree() const {
        if (is_zero()) return -1;
        return static_cast<std::int64_t>(coeffs.size()) - 1;
    }

    [[nodiscard]] Rational leading_coeff() const {
        return coeffs.empty() ? Rational{0} : coeffs.back();
    }

    [[nodiscard]] Rational coeff(std::size_t i) const {
        if (i < coeffs.size()) return coeffs[i];
        return Rational{0};
    }

    DensePoly& operator+=(const DensePoly& o) {
        if (var.empty()) var = o.var;
        if (o.coeffs.size() > coeffs.size()) coeffs.resize(o.coeffs.size(), Rational{0});
        for (std::size_t i = 0; i < o.coeffs.size(); ++i) {
            coeffs[i] += o.coeffs[i];
        }
        normalize();
        return *this;
    }

    DensePoly& operator-=(const DensePoly& o) {
        if (var.empty()) var = o.var;
        if (o.coeffs.size() > coeffs.size()) coeffs.resize(o.coeffs.size(), Rational{0});
        for (std::size_t i = 0; i < o.coeffs.size(); ++i) {
            coeffs[i] -= o.coeffs[i];
        }
        normalize();
        return *this;
    }

    friend DensePoly operator-(DensePoly a) {
        for (auto& c : a.coeffs) c = -c;
        return a;
    }

    friend DensePoly operator+(DensePoly a, const DensePoly& b) { a += b; return a; }
    friend DensePoly operator-(DensePoly a, const DensePoly& b) { a -= b; return a; }

    friend DensePoly operator*(const DensePoly& a, const DensePoly& b) {
        if (a.is_zero() || b.is_zero()) {
            std::string v = a.var.empty() ? b.var : a.var;
            return DensePoly(v, Rational{0});
        }
        std::string v = a.var.empty() ? b.var : a.var;
        std::vector<Rational> res(a.coeffs.size() + b.coeffs.size() - 1, Rational{0});
        for (std::size_t i = 0; i < a.coeffs.size(); ++i) {
            if (a.coeffs[i] == Rational{0}) continue;
            for (std::size_t j = 0; j < b.coeffs.size(); ++j) {
                res[i + j] += a.coeffs[i] * b.coeffs[j];
            }
        }
        return DensePoly(v, std::move(res));
    }

    [[nodiscard]] UExpr to_expr() const {
        if (is_zero()) return Expr::number_int(0);
        UExpr sum = nullptr;
        for (std::size_t i = 0; i < coeffs.size(); ++i) {
            if (coeffs[i] == Rational{0}) continue;
            UExpr term;
            if (i == 0) {
                term = Expr::number(coeffs[i]);
            } else {
                UExpr v = (i == 1) ? Expr::variable(var)
                                   : Expr::pow(Expr::variable(var), Expr::number_int(static_cast<std::int64_t>(i)));
                if (coeffs[i] == Rational{1}) {
                    term = std::move(v);
                } else if (coeffs[i] == Rational{-1}) {
                    term = Expr::neg(std::move(v));
                } else {
                    term = Expr::mul(Expr::number(coeffs[i]), std::move(v));
                }
            }
            if (!sum) sum = std::move(term);
            else sum = Expr::add(std::move(sum), std::move(term));
        }
        return sum ? std::move(sum) : Expr::number_int(0);
    }

    // Entry point: TEXT goes in and is resolved ONCE. Below this line nothing
    // compares names — the recursion carries the resolved IDENTITY (Var). An INVALID
    // Var means "the target variable is not fixed yet", the state the old empty-name
    // string signalled; such a tree ADOPTS its own variable instead of refusing.
    static std::optional<DensePoly> from_expr(const Expr& e, std::string_view target_var) {
        return from_expr_id(e, find_var(target_var));
    }

    static std::optional<DensePoly> from_expr_id(const Expr& e, Var target) {
        const std::string_view target_var{name_of(target.id())};   // empty ⇔ not fixed
        if (e.is_zero()) return DensePoly(target_var, Rational{0});
        if (e.op == Expr::Op::Number) {
            if (e.num().is_rational()) return DensePoly(target_var, e.num().to_rational());
            return std::nullopt;
        }
        if (e.op == Expr::Op::Variable) {
            if (target.valid() && target.matches(e.sym_id())) {
                return DensePoly(target_var, std::vector<Rational>{Rational{0}, Rational{1}});
            }
            if (!target.valid()) {
                // Target not fixed yet: this leaf BECOMES the polynomial's variable.
                return DensePoly(name_of(e.sym_id()),
                                 std::vector<Rational>{Rational{0}, Rational{1}});
            }
            return std::nullopt;
        }
        if (e.op == Expr::Op::Neg && e.lhs) {
            auto inner = from_expr_id(*e.lhs, target);
            if (inner) return -(*inner);
            return std::nullopt;
        }
        if (e.op == Expr::Op::Add && e.lhs && e.rhs) {
            auto l = from_expr_id(*e.lhs, target);
            auto r = from_expr_id(*e.rhs, target);
            if (l && r) return *l + *r;
            return std::nullopt;
        }
        if (e.op == Expr::Op::Sub && e.lhs && e.rhs) {
            auto l = from_expr_id(*e.lhs, target);
            auto r = from_expr_id(*e.rhs, target);
            if (l && r) return *l - *r;
            return std::nullopt;
        }
        if (e.op == Expr::Op::Mul && e.lhs && e.rhs) {
            auto l = from_expr_id(*e.lhs, target);
            auto r = from_expr_id(*e.rhs, target);
            if (l && r) return *l * *r;
            return std::nullopt;
        }
        if (e.op == Expr::Op::Pow && e.lhs && e.rhs) {
            if (e.lhs->op == Expr::Op::Variable
                && (!target.valid() || target.matches(e.lhs->sym_id()))
                && e.rhs->op == Expr::Op::Number) {
                auto p = e.rhs->num().as_int();
                if (p && *p >= 0 && *p <= 1000) {
                    std::string_view actual_var = target.valid() ? target_var : name_of(e.lhs->sym_id());
                    std::vector<Rational> c(static_cast<std::size_t>(*p) + 1, Rational{0});
                    c.back() = Rational{1};
                    return DensePoly(actual_var, std::move(c));
                }
            }
            return std::nullopt;
        }
        return std::nullopt;
    }
};

} // namespace algebra::detail::polynomial
