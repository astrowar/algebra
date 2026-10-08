#pragma once
// ── Simplification — internal machinery ───────────────────────────────────────
// The building blocks used by simplify(): term analysis (degree / key /
// coefficient), Add-tree flattening, and the two "combine like terms"
// strategies. Internal: include <algebra/simplify.hpp>.

#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace algebra {
namespace detail {

// Exact integer square root (perfect squares only); nullopt otherwise.
template <Numeric N>
auto sqrt_fold(N v) -> std::optional<N> {
    if constexpr (std::same_as<N, int>) {
        if (v < 0) return std::nullopt;
        int r = static_cast<int>(std::sqrt(static_cast<double>(v)));
        while (r * r < v) ++r;
        while (r > 0 && r * r > v) --r;
        if (r * r == v) return r;
        return std::nullopt;
    } else if constexpr (std::same_as<N, Rational>) {
        if (v < Rational{0}) return std::nullopt;
        auto num = v.numerator();
        auto den = v.denominator();
        auto isqrt = [](std::int64_t x) -> std::optional<std::int64_t> {
            if (x < 0) return std::nullopt;
            std::int64_t r = static_cast<std::int64_t>(std::sqrt(static_cast<double>(x)));
            while (r * r < x) ++r;
            while (r > 0 && r * r > x) --r;
            if (r * r == x) return r;
            return std::nullopt;
        };
        auto sn = isqrt(num);
        auto sd = isqrt(den);
        if (sn && sd) return Rational{*sn, *sd};
        return std::nullopt;
    } else {
        if (v < N{0}) return std::nullopt;
        return static_cast<N>(std::sqrt(static_cast<double>(v)));
    }
}

// A single term in a flattened sum.
template <Numeric N>
struct Term {
    std::unique_ptr<Expr<N>> expr;
};

// ── Term analysis ─────────────────────────────────────────────────────────────

// Degree of a single term (Number → 0, Variable → 1, Pow → exponent,
// Mul → sum of operand degrees).
template <Numeric N>
int degree_of(const Expr<N>& t) {
    using E = Expr<N>;
    switch (t.op) {
        case E::Op::Number:   return 0;
        case E::Op::Variable: return 1;
        case E::Op::Neg:      return degree_of(*t.lhs);
        case E::Op::Pow:
            if (t.rhs->op == E::Op::Number) return static_cast<int>(t.rhs->value);
            return 0;
        case E::Op::Mul:
            return degree_of(*t.lhs) + degree_of(*t.rhs);
        default: return 0;
    }
}

// Render a number as a string (full precision for floating point).
template <Numeric N>
std::string to_key_str(const N& v) {
    std::ostringstream os;
    if constexpr (std::is_floating_point_v<N>)
        os.precision(std::numeric_limits<N>::max_digits10);
    os << v;
    return os.str();
}

// Canonical key for like-term matching (sorted var:power pairs).
// "x:1|y:2" for x * y^2. Empty string for pure numbers.
template <Numeric N>
std::string term_key(const Expr<N>& t) {
    using E = Expr<N>;
    switch (t.op) {
        case E::Op::Number:   return {};
        case E::Op::Variable: return t.name + ":1";
        case E::Op::Neg:      return term_key(*t.lhs);
        case E::Op::Pow:
            if (t.lhs->op == E::Op::Variable && t.rhs->op == E::Op::Number)
                return t.lhs->name + ":" + to_key_str(t.rhs->value);
            return {};
        case E::Op::Mul: {
            std::string a = term_key(*t.lhs);
            std::string b = term_key(*t.rhs);
            if (a.empty()) return b;
            if (b.empty()) return a;
            // Split on '|', merge, sort
            auto split = [](std::string s) -> std::vector<std::string> {
                std::vector<std::string> parts;
                std::size_t start = 0;
                while (true) {
                    auto pos = s.find('|', start);
                    if (pos == std::string::npos) { parts.push_back(s.substr(start)); break; }
                    parts.push_back(s.substr(start, pos - start));
                    start = pos + 1;
                }
                return parts;
            };
            auto merged = split(a);
            for (auto& p : split(b)) merged.push_back(std::move(p));
            std::sort(merged.begin(), merged.end());
            std::string key;
            for (std::size_t i = 0; i < merged.size(); ++i) {
                if (i) key += '|';
                key += merged[i];
            }
            return key;
        }
        case E::Op::Apply:
            return "func:" + t.name;
        default: return {};
    }
}

// Extract numeric coefficient from a term (sign-aware).
template <Numeric N>
N term_coeff(const Expr<N>& t) {
    using E = Expr<N>;
    switch (t.op) {
        case E::Op::Number:   return t.value;
        case E::Op::Variable: return N{1};
        case E::Op::Neg:      return -term_coeff(*t.lhs);
        case E::Op::Pow:      return N{1};
        case E::Op::Mul:
            if (t.lhs->op == E::Op::Number) return t.lhs->value * term_coeff(*t.rhs);
            if (t.rhs->op == E::Op::Number) return t.rhs->value * term_coeff(*t.lhs);
            return term_coeff(*t.lhs) * term_coeff(*t.rhs);
        default: return N{1};
    }
}

// ── Flattening ────────────────────────────────────────────────────────────────

// Flatten an Add/Sub/Neg tree into a flat list of signed terms.
template <Numeric N>
void flatten_add(std::unique_ptr<Expr<N>> node, std::vector<Term<N>>& out) {
    using E = Expr<N>;
    if (node->op == E::Op::Add) {
        flatten_add(std::move(node->lhs), out);
        flatten_add(std::move(node->rhs), out);
    } else if (node->op == E::Op::Sub) {
        flatten_add(std::move(node->lhs), out);
        if (node->rhs->op == E::Op::Number) {
            out.push_back({E::number(-node->rhs->value)});
        } else {
            out.push_back({E::neg(std::move(node->rhs))});
        }
    } else if (node->op == E::Op::Neg) {
        // Distribute negation: -(a+b) → -a, -b
        if (node->lhs->op == E::Op::Add) {
            if (node->lhs->lhs->op == E::Op::Number)
                out.push_back({E::number(-node->lhs->lhs->value)});
            else
                out.push_back({E::neg(std::move(node->lhs->lhs))});
            if (node->lhs->rhs->op == E::Op::Number)
                out.push_back({E::number(-node->lhs->rhs->value)});
            else
                out.push_back({E::neg(std::move(node->lhs->rhs))});
        } else if (node->lhs->op == E::Op::Sub) {
            if (node->lhs->lhs->op == E::Op::Number)
                out.push_back({E::number(-node->lhs->lhs->value)});
            else
                out.push_back({E::neg(std::move(node->lhs->lhs))});
            out.push_back({std::move(node->lhs->rhs)});
        } else if (node->lhs->op == E::Op::Neg) {
            out.push_back({std::move(node->lhs->lhs)});
        } else if (node->lhs->op == E::Op::Number) {
            out.push_back({E::number(-node->lhs->value)});
        } else {
            out.push_back({std::move(node)});
        }
    } else {
        out.push_back({std::move(node)});
    }
}

// ── Combine strategies ────────────────────────────────────────────────────────

// Combine like variables in a product: (ca·x^pa) * (cb·x^pb) → (ca*cb)·x^(pa+pb).
// Returns the combined node when both factors are like monomials (or a pure
// coefficient times a monomial), nullopt otherwise.
template <Numeric N>
std::optional<std::unique_ptr<Expr<N>>> combine_mul_terms(const Expr<N>& lhs, const Expr<N>& rhs) {
    using E = Expr<N>;
    // Extract (coeff, var_name, power) from:
    //   Num(n)          → (n, "", 0)
    //   Var(x)          → (1, "x", 1)
    //   Pow(Var, Num)   → (1, "x", n)
    //   Mul(Num, Var)   → (n, "x", 1)
    //   Mul(Num, Pow)   → (n, "x", p)
    auto extract = [](const E& t, N& coeff, std::string& var, int& power) -> bool {
        if (t.op == E::Op::Number) { coeff = t.value; var.clear(); power = 0; return true; }
        if (t.op == E::Op::Variable) { coeff = N{1}; var = t.name; power = 1; return true; }
        if (t.op == E::Op::Pow) {
            if (t.lhs->op == E::Op::Variable && t.rhs->op == E::Op::Number) {
                coeff = N{1}; var = t.lhs->name; power = static_cast<int>(t.rhs->value);
                return true;
            }
        }
        if (t.op == E::Op::Mul) {
            // Mul(Num, Var) or Mul(Var, Num)
            if (t.lhs->op == E::Op::Number && t.rhs->op == E::Op::Variable) {
                coeff = t.lhs->value; var = t.rhs->name; power = 1; return true;
            }
            if (t.rhs->op == E::Op::Number && t.lhs->op == E::Op::Variable) {
                coeff = t.rhs->value; var = t.lhs->name; power = 1; return true;
            }
            // Mul(Num, Pow(Var, n)) or Mul(Pow(Var, n), Num)
            if (t.lhs->op == E::Op::Number && t.rhs->op == E::Op::Pow &&
                t.rhs->lhs->op == E::Op::Variable && t.rhs->rhs->op == E::Op::Number) {
                coeff = t.lhs->value; var = t.rhs->lhs->name;
                power = static_cast<int>(t.rhs->rhs->value); return true;
            }
            if (t.rhs->op == E::Op::Number && t.lhs->op == E::Op::Pow &&
                t.lhs->lhs->op == E::Op::Variable && t.lhs->rhs->op == E::Op::Number) {
                coeff = t.rhs->value; var = t.lhs->lhs->name;
                power = static_cast<int>(t.lhs->rhs->value); return true;
            }
        }
        return false;
    };

    N ca, cb;
    std::string va, vb;
    int pa = 0, pb = 0;
    if (!extract(lhs, ca, va, pa) || !extract(rhs, cb, vb, pb))
        return std::nullopt;

    // Both have the same variable → combine: (ca*cb) * var^(pa+pb)
    if (!va.empty() && va == vb) {
        auto new_coeff = ca * cb;
        auto new_power = pa + pb;
        auto base = E::variable(va);
        if (new_power == 1) {
            if (new_coeff == N{1}) return base;
            return E::mul(E::number(new_coeff), std::move(base));
        }
        auto pow_node = E::pow(std::move(base), E::number(static_cast<N>(new_power)));
        if (new_coeff == N{1}) return pow_node;
        return E::mul(E::number(new_coeff), std::move(pow_node));
    }
    // One is pure number, other is coeff*var^p → multiply coefficients
    if (va.empty() && !vb.empty()) {
        auto new_coeff = ca * cb;
        auto base = E::variable(vb);
        if (pb == 1) {
            if (new_coeff == N{1}) return base;
            return E::mul(E::number(new_coeff), std::move(base));
        }
        auto pow_node = E::pow(std::move(base), E::number(static_cast<N>(pb)));
        if (new_coeff == N{1}) return pow_node;
        return E::mul(E::number(new_coeff), std::move(pow_node));
    }
    if (!va.empty() && vb.empty()) {
        auto new_coeff = ca * cb;
        auto base = E::variable(va);
        if (pa == 1) {
            if (new_coeff == N{1}) return base;
            return E::mul(E::number(new_coeff), std::move(base));
        }
        auto pow_node = E::pow(std::move(base), E::number(static_cast<N>(pa)));
        if (new_coeff == N{1}) return pow_node;
        return E::mul(E::number(new_coeff), std::move(pow_node));
    }
    return std::nullopt;
}

// Flatten a sum, combine like terms (by key), and rebuild a left-leaning Add
// tree sorted by degree (descending).
template <Numeric N>
std::unique_ptr<Expr<N>> combine_add_terms(std::unique_ptr<Expr<N>> node) {
    using E = Expr<N>;
    std::vector<Term<N>> terms;
    flatten_add(std::move(node), terms);

    // Extract shape (term without its numeric coefficient).
    auto shape_of = [](const E& t) -> std::unique_ptr<E> {
        const E* inner = &t;
        if (inner->op == E::Op::Neg)
            inner = inner->lhs.get();
        if (inner->op == E::Op::Mul) {
            if (inner->lhs->op == E::Op::Number) return inner->rhs->clone();
            if (inner->rhs->op == E::Op::Number) return inner->lhs->clone();
        }
        return inner->clone();
    };

    // Group by key: accumulate coefficients.
    struct Entry { N coeff{}; std::unique_ptr<E> shape; };
    std::vector<Entry> entries;
    std::map<std::string, int> index;
    N constant = N{0};

    for (auto& t : terms) {
        auto key = term_key(*t.expr);
        auto coeff = term_coeff(*t.expr);

        if (key.empty()) {
            constant += coeff;
        } else {
            auto it = index.find(key);
            if (it != index.end()) {
                entries[it->second].coeff += coeff;
            } else {
                index[key] = static_cast<int>(entries.size());
                entries.push_back({coeff, shape_of(*t.expr)});
            }
        }
    }

    // Build result terms.
    std::vector<Term<N>> result;
    if (constant != N{0})
        result.push_back({E::number(constant)});

    for (auto& e : entries) {
        if (e.coeff == N{0}) continue;
        if (e.coeff == N{1}) {
            result.push_back({std::move(e.shape)});
        } else if (e.coeff == N{-1}) {
            result.push_back({E::neg(std::move(e.shape))});
        } else {
            result.push_back({E::mul(E::number(e.coeff), std::move(e.shape))});
        }
    }

    if (result.empty()) return E::number(N{0});

    std::stable_sort(result.begin(), result.end(),
        [](const Term<N>& a, const Term<N>& b) {
            return degree_of(*a.expr) > degree_of(*b.expr);
        });

    auto acc = std::move(result.front().expr);
    for (std::size_t i = 1; i < result.size(); ++i)
        acc = E::add(std::move(acc), std::move(result[i].expr));
    return acc;
}

} // namespace detail
} // namespace algebra
