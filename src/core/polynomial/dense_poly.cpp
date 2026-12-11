// ── Aritmética de DensePoly — FUNÇÕES LIVRES sobre DADOS PUROS ────────────────────────
// "Dados != Função" (política 2026-12-11): DensePoly guarda estado e nada mais; tudo que
// opera sobre ele é função livre deste arquivo. Dois motivos, ambos medidos:
//
//   ROM primeiro — corpo de função em header público é cobrado POR TU. Enquantos os
//   operadores viviam dentro da classe, cada includer de dense_poly.hpp emitia sua cópia;
//   agora existe UM corpo por função (mesmo mecanismo de num_value_ops.cpp / key_list.cpp).
//   Lentidão é aceitável no alvo; código que não cabe não é.
//
//   Chave por identidade — a variável é SymbolId, não nome: nenhuma string nesta camada.
//   O texto aparece só nas duas fronteiras (entrada: dense_from_expr resolve UMA vez;
//   saída: dense_to_expr decodifica ao montar a árvore).
#include <algebra/polynomial/dense_poly.hpp>

namespace algebra::detail::polynomial {

void dense_normalize(DensePoly& p) {
    while (p.coeffs.size() > 1 && p.coeffs.back() == Rational{0}) p.coeffs.pop_back();
    if (p.coeffs.empty()) p.coeffs.push_back(Rational{0});
}

bool dense_is_zero(const DensePoly& p) {
    return p.coeffs.size() == 1 && p.coeffs[0] == Rational{0};
}

std::int64_t dense_degree(const DensePoly& p) {
    if (dense_is_zero(p)) return -1;
    return static_cast<std::int64_t>(p.coeffs.size()) - 1;
}

Rational dense_leading_coeff(const DensePoly& p) {
    return p.coeffs.empty() ? Rational{0} : p.coeffs.back();
}

Rational dense_coeff(const DensePoly& p, std::size_t i) {
    return i < p.coeffs.size() ? p.coeffs[i] : Rational{0};
}

DensePoly dense_neg(DensePoly a) {
    for (auto& c : a.coeffs) c = -c;
    return a;
}

// A variável resultante: a do lado já fixado, ou a do outro quando ainda não há.
static auto pick_var(const DensePoly& a, const DensePoly& b) -> SymbolId {
    return a.var != kNoSymbol ? a.var : b.var;
}

DensePoly dense_add(const DensePoly& a, const DensePoly& b) {
    DensePoly out{pick_var(a, b), {}};
    out.coeffs.resize(std::max(a.coeffs.size(), b.coeffs.size()), Rational{0});
    for (std::size_t i = 0; i < a.coeffs.size(); ++i) out.coeffs[i] += a.coeffs[i];
    for (std::size_t i = 0; i < b.coeffs.size(); ++i) out.coeffs[i] += b.coeffs[i];
    dense_normalize(out);
    return out;
}

DensePoly dense_sub(const DensePoly& a, const DensePoly& b) {
    DensePoly out{pick_var(a, b), {}};
    out.coeffs.resize(std::max(a.coeffs.size(), b.coeffs.size()), Rational{0});
    for (std::size_t i = 0; i < a.coeffs.size(); ++i) out.coeffs[i] += a.coeffs[i];
    for (std::size_t i = 0; i < b.coeffs.size(); ++i) out.coeffs[i] -= b.coeffs[i];
    dense_normalize(out);
    return out;
}

DensePoly dense_mul(const DensePoly& a, const DensePoly& b) {
    const SymbolId v = pick_var(a, b);
    if (dense_is_zero(a) || dense_is_zero(b)) return DensePoly{v, {Rational{0}}};
    std::vector<Rational> res(a.coeffs.size() + b.coeffs.size() - 1, Rational{0});
    for (std::size_t i = 0; i < a.coeffs.size(); ++i) {
        if (a.coeffs[i] == Rational{0}) continue;
        for (std::size_t j = 0; j < b.coeffs.size(); ++j)
            res[i + j] += a.coeffs[i] * b.coeffs[j];
    }
    DensePoly out{v, std::move(res)};
    dense_normalize(out);
    return out;
}

// ── Árvore → polinômio (identidade entra; este módulo nunca vê texto) ───────────────
std::optional<DensePoly> dense_from_expr_id(const Expr& e, Var target) {
    if (expr_is_zero(e)) return DensePoly{target.id(), {Rational{0}}};
    if (e.op == Expr::Op::Number) {
        if (!e.num().is_rational()) return std::nullopt;
        return DensePoly{target.id(), {e.num().to_rational()}};
    }
    if (e.op == Expr::Op::Variable) {
        // Alvo fixado: só casa se for ESTE símbolo. Alvo não fixado: a folha vira a
        // variável do polinômio (é o papel que o nome vazio cumpria antes).
        if (target.valid()) {
            if (!target.matches(e.sym_id())) return std::nullopt;
            return DensePoly{target.id(), {Rational{0}, Rational{1}}};
        }
        return DensePoly{e.sym_id(), {Rational{0}, Rational{1}}};
    }
    if (e.op == Expr::Op::Neg && e.lhs) {
        auto inner = dense_from_expr_id(*e.lhs, target);
        if (!inner) return std::nullopt;
        return dense_neg(std::move(*inner));
    }
    if ((e.op == Expr::Op::Add || e.op == Expr::Op::Sub || e.op == Expr::Op::Mul)
        && e.lhs && e.rhs) {
        auto l = dense_from_expr_id(*e.lhs, target);
        auto r = dense_from_expr_id(*e.rhs, target);
        if (!l || !r) return std::nullopt;
        if (e.op == Expr::Op::Add) return dense_add(*l, *r);
        if (e.op == Expr::Op::Sub) return dense_sub(*l, *r);
        return dense_mul(*l, *r);
    }
    if (e.op == Expr::Op::Pow && e.lhs && e.rhs) {
        if (e.lhs->op != Expr::Op::Variable || e.rhs->op != Expr::Op::Number)
            return std::nullopt;
        if (target.valid() && !target.matches(e.lhs->sym_id())) return std::nullopt;
        const auto p = e.rhs->num().as_int();
        if (!p || *p < 0 || *p > 1000) return std::nullopt;
        const SymbolId v = target.valid() ? target.id() : e.lhs->sym_id();
        std::vector<Rational> c(static_cast<std::size_t>(*p) + 1, Rational{0});
        c.back() = Rational{1};
        return DensePoly{v, std::move(c)};
    }
    return std::nullopt;
}

// ── Polinômio → árvore (borda de SAÍDA: a identidade volta a ser nome aqui) ──────────
UExpr dense_to_expr(const DensePoly& p) {
    using E = Expr;
    if (dense_is_zero(p)) return E::number_int(0);
    UExpr sum = nullptr;
    for (std::size_t i = 0; i < p.coeffs.size(); ++i) {
        if (p.coeffs[i] == Rational{0}) continue;
        UExpr term;
        if (i == 0) {
            term = E::number(p.coeffs[i]);
        } else {
            UExpr v = (i == 1)
                ? E::variable(name_of(p.var))
                : E::pow(E::variable(name_of(p.var)),
                         E::number_int(static_cast<std::int64_t>(i)));
            if (p.coeffs[i] == Rational{1}) {
                term = std::move(v);
            } else if (p.coeffs[i] == Rational{-1}) {
                term = E::neg(std::move(v));
            } else {
                term = E::mul(E::number(p.coeffs[i]), std::move(v));
            }
        }
        sum = sum ? E::add(std::move(sum), std::move(term)) : std::move(term);
    }
    return sum ? std::move(sum) : E::number_int(0);
}

}  // namespace algebra::detail::polynomial