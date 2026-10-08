#pragma once
// ── Expression tree ────────────────────────────────────────────────────────────
// Expr<N> is a move-only expression tree constrained by the Numeric concept:
// leaves are Number / Variable; internal nodes are unary Neg, binary
// Add/Sub/Mul/Div/Pow, or variadic Apply(name, args...).
//
// Parsing lives in <algebra/parser.hpp>.

#include <algebra/numeric.hpp>

#include <algorithm>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace algebra {

// ── Concept ────────────────────────────────────────────────────────────────────

template <typename T>
concept Numeric =
    std::default_initializable<T> &&
    std::constructible_from<T, int> &&
    requires(T a, T b) {
        { -a }  -> std::same_as<T>;
        { a + b } -> std::same_as<T>;
        { a - b } -> std::same_as<T>;
        { a * b } -> std::same_as<T>;
        { a / b } -> std::same_as<T>;
        { a < b } -> std::same_as<bool>;
        { a == b } -> std::same_as<bool>;
    };

template <Numeric N>
class Expr {
public:
    enum class Op { Number, Variable, Neg, Add, Sub, Mul, Div, Pow, Apply };

    N           value{};
    std::string name;
    Op          op    = Op::Number;
    std::unique_ptr<Expr> lhs;
    std::unique_ptr<Expr> rhs;
    std::vector<std::unique_ptr<Expr>> args; // for Apply: function arguments

    Expr() = default;
    Expr(Expr&&) noexcept = default;
    Expr& operator=(Expr&&) noexcept = default;
    Expr(const Expr&) = delete;
    Expr& operator=(const Expr&) = delete;

    // ── Factories ──────────────────────────────────────────────────────────

    [[nodiscard]] static auto number(N v) -> std::unique_ptr<Expr> {
        auto e = std::make_unique<Expr>();
        e->op    = Op::Number;
        e->value = std::move(v);
        return e;
    }

    [[nodiscard]] static auto variable(std::string_view n) -> std::unique_ptr<Expr> {
        auto e  = std::make_unique<Expr>();
        e->op   = Op::Variable;
        e->name = n;
        return e;
    }

    [[nodiscard]] static auto neg(std::unique_ptr<Expr> operand) -> std::unique_ptr<Expr> {
        auto e     = std::make_unique<Expr>();
        e->op  = Op::Neg;
        e->lhs = std::move(operand);
        return e;
    }

    [[nodiscard]] static auto add(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r) -> std::unique_ptr<Expr> {
        auto e = std::make_unique<Expr>();
        e->op  = Op::Add;
        e->lhs = std::move(l);
        e->rhs = std::move(r);
        return e;
    }

    [[nodiscard]] static auto sub(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r) -> std::unique_ptr<Expr> {
        auto e = std::make_unique<Expr>();
        e->op  = Op::Sub;
        e->lhs = std::move(l);
        e->rhs = std::move(r);
        return e;
    }

    [[nodiscard]] static auto mul(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r) -> std::unique_ptr<Expr> {
        auto e = std::make_unique<Expr>();
        e->op  = Op::Mul;
        e->lhs = std::move(l);
        e->rhs = std::move(r);
        return e;
    }

    [[nodiscard]] static auto div(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r) -> std::unique_ptr<Expr> {
        auto e = std::make_unique<Expr>();
        e->op  = Op::Div;
        e->lhs = std::move(l);
        e->rhs = std::move(r);
        return e;
    }

    [[nodiscard]] static auto pow(std::unique_ptr<Expr> base, std::unique_ptr<Expr> exp) -> std::unique_ptr<Expr> {
        auto e = std::make_unique<Expr>();
        e->op  = Op::Pow;
        e->lhs = std::move(base);
        e->rhs = std::move(exp);
        return e;
    }

    // Function application: name(arg1, arg2, ..., argN)
    [[nodiscard]] static auto apply(std::string_view name,
                                    std::vector<std::unique_ptr<Expr>> a) -> std::unique_ptr<Expr> {
        auto e     = std::make_unique<Expr>();
        e->op   = Op::Apply;
        e->name = name;
        e->args = std::move(a);
        return e;
    }

    // ── Evaluation ─────────────────────────────────────────────────────────

    [[nodiscard]] auto evaluate() const -> N {
        switch (op) {
            case Op::Number:   return value;
            case Op::Variable:
                throw std::runtime_error{"cannot evaluate: " + print()};
            case Op::Neg:      return -lhs->evaluate();
            case Op::Add:      return lhs->evaluate() + rhs->evaluate();
            case Op::Sub:      return lhs->evaluate() - rhs->evaluate();
            case Op::Mul:      return lhs->evaluate() * rhs->evaluate();
            case Op::Div:      return lhs->evaluate() / rhs->evaluate();
            case Op::Pow: {
                auto b = lhs->evaluate();
                auto e = rhs->evaluate();
                if constexpr (std::same_as<N, int> || std::same_as<N, Rational>) {
                    auto ei = static_cast<int>(e);
                    if (e != static_cast<N>(ei) || ei < 0 || ei > 100)
                        throw std::runtime_error{"evaluate: exponent must be a non-negative integer"};
                    N r = N{1};
                    for (int i = 0; i < ei; ++i) {
                        if constexpr (std::same_as<N, int>) {
                            if (b != 0 && r > std::numeric_limits<int>::max() / b)
                                throw std::runtime_error{"evaluate: integer overflow in Pow"};
                        }
                        r = r * b;
                    }
                    return r;
                } else {
                    return static_cast<N>(std::pow(static_cast<double>(b), static_cast<double>(e)));
                }
            }
            case Op::Apply: {
                if (args.size() != 1)
                    throw std::runtime_error{"evaluate: unsupported arity for " + name};
                auto a = args[0]->evaluate();
                if (name == "fact") {
                    auto ni = static_cast<int>(a);
                    if (a != static_cast<N>(ni) || ni < 0)
                        throw std::runtime_error{"evaluate: factorial requires non-negative integer"};
                    N r = N{1};
                    for (int i = 2; i <= ni; ++i) r = r * static_cast<N>(i);
                    return r;
                }
                if (name == "sqrt") {
                    if constexpr (std::same_as<N, int>) {
                        auto ni = static_cast<int>(a);
                        int r = static_cast<int>(std::sqrt(static_cast<double>(ni)));
                        while (r * r < ni) ++r;
                        while (r > 0 && r * r > ni) --r;
                        if (r * r != ni)
                            throw std::runtime_error{"evaluate: sqrt of non-perfect-square int"};
                        return r;
                    } else if constexpr (std::same_as<N, Rational>) {
                        if (a < Rational{0})
                            throw std::runtime_error{"evaluate: sqrt of negative"};
                        auto num = a.numerator();
                        auto den = a.denominator();
                        auto isqrt = [](std::int64_t x) -> std::optional<std::int64_t> {
                            std::int64_t r = static_cast<std::int64_t>(std::sqrt(static_cast<double>(x)));
                            while (r * r < x) ++r;
                            while (r > 0 && r * r > x) --r;
                            if (r * r == x) return r;
                            return std::nullopt;
                        };
                        auto sn = isqrt(num);
                        auto sd = isqrt(den);
                        if (!sn || !sd)
                            throw std::runtime_error{"evaluate: sqrt of non-perfect-square Rational"};
                        return Rational{*sn, *sd};
                    } else {
                        if (a < N{0})
                            throw std::runtime_error{"evaluate: sqrt of negative"};
                        return static_cast<N>(std::sqrt(static_cast<double>(a)));
                    }
                }
                throw std::runtime_error{"evaluate: unknown function '" + name + "'"};
            }
        }
        throw std::runtime_error{"cannot evaluate: " + print()};
    }

    // ── Tree operations ────────────────────────────────────────────────────

    [[nodiscard]] auto clone() const -> std::unique_ptr<Expr> {
        auto e = std::make_unique<Expr>();
        e->op    = op;
        e->value = value;
        e->name  = name;
        if (lhs) e->lhs = lhs->clone();
        if (rhs) e->rhs = rhs->clone();
        for (auto& a : args) e->args.push_back(a->clone());
        return e;
    }

    [[nodiscard]] auto print() const -> std::string {
        std::ostringstream os;
        print_into(os, 0);
        return os.str();
    }

    // ── Structural helpers ─────────────────────────────────────────────────

    [[nodiscard]] auto is_number(N v) const -> bool {
        return op == Op::Number && value == v;
    }

    [[nodiscard]] auto is_var(std::string_view n) const -> bool {
        return op == Op::Variable && name == n;
    }

    // Sorted list of distinct variable names occurring in the tree.
    [[nodiscard]] auto free_variables() const -> std::vector<std::string> {
        std::vector<std::string> out;
        std::function<void(const Expr&)> walk = [&](const Expr& e) {
            switch (e.op) {
                case Op::Variable: out.push_back(e.name); break;
                case Op::Neg:      walk(*e.lhs); break;
                case Op::Add:
                case Op::Sub:
                case Op::Mul:
                case Op::Div:
                case Op::Pow:      walk(*e.lhs); walk(*e.rhs); break;
                case Op::Apply:    for (auto& a : e.args) walk(*a); break;
                case Op::Number:   break;
            }
        };
        walk(*this);
        std::sort(out.begin(), out.end());
        out.erase(std::unique(out.begin(), out.end()), out.end());
        return out;
    }

private:
    static constexpr int prec_add = 0;
    static constexpr int prec_mul = 1;
    static constexpr int prec_pow = 2;

    void print_into(std::ostringstream& os, int parent_prec) const {
        int my_prec = prec_add;

        switch (op) {
            case Op::Number:   os << value; return;
            case Op::Variable: os << name;  return;

            case Op::Neg:
                os << '-';
                lhs->print_into(os, prec_pow);
                return;

            case Op::Add:
            case Op::Sub:
                my_prec = prec_add; break;
            case Op::Mul:
                my_prec = prec_mul; break;
            case Op::Pow:
                my_prec = prec_pow; break;
            default: break;
        }

        bool need_parens = my_prec < parent_prec;
        if (need_parens) os << '(';

        switch (op) {
            case Op::Add:
                lhs->print_into(os, my_prec);
                if (rhs->op == Op::Number && rhs->value < N{}) {
                    os << " - " << -rhs->value;
                } else if (rhs->op == Op::Neg) {
                    os << " - ";
                    rhs->lhs->print_into(os, my_prec);
                } else {
                    os << " + ";
                    rhs->print_into(os, my_prec);
                }
                break;
            case Op::Sub:
                lhs->print_into(os, my_prec);
                os << " - ";
                rhs->print_into(os, my_prec);
                break;
            case Op::Mul:
                if (lhs->is_number(N{1})) {
                    rhs->print_into(os, my_prec);
                } else if (lhs->op == Op::Number && rhs->op == Op::Variable) {
                    os << lhs->value << rhs->name;
                } else if (rhs->op == Op::Number && lhs->op == Op::Variable) {
                    os << rhs->value << lhs->name;
                } else if (lhs->op == Op::Variable && rhs->op == Op::Variable) {
                    // Print variables in alphabetical order
                    if (lhs->name > rhs->name) {
                        os << rhs->name << " * " << lhs->name;
                    } else {
                        os << lhs->name << " * " << rhs->name;
                    }
                } else {
                    lhs->print_into(os, my_prec);
                    os << " * ";
                    rhs->print_into(os, my_prec);
                }
                break;
            case Op::Div:
                lhs->print_into(os, my_prec);
                os << " / ";
                rhs->print_into(os, my_prec);
                break;
            case Op::Pow:
                lhs->print_into(os, my_prec + 1);
                os << '^';
                if (rhs->op == Op::Number) {
                    os << rhs->value;
                } else {
                    rhs->print_into(os, my_prec + 1);
                }
                break;
            case Op::Apply:
                if (name == "fact" && args.size() == 1) {
                    args[0]->print_into(os, prec_pow);
                    os << '!';
                } else {
                    os << name << '(';
                    for (std::size_t i = 0; i < args.size(); ++i) {
                        if (i) os << ", ";
                        args[i]->print_into(os, prec_add);
                    }
                    os << ')';
                }
                break;
            default: break;
        }

        if (need_parens) os << ')';
    }
};

} // namespace algebra
