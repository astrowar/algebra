// ── Accessors + structural predicates for <algebra/expr/expr.hpp> ──────────────
// Companion TU to expr_ops.cpp: the small member bodies (Extra materialization,
// id decode, one-line predicates) live HERE so TUs including expr.hpp compile
// declarations only. Moved out of the header per TODO_PRIORITARIO.md hygiene.
#include <algebra/core/text_sink.hpp>
#include <algebra/expr/expr.hpp>

#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra {

// ── Structural predicates ─────────────────────────────────────────────────────

// PREDICADOS SOBRE O DADO ("Dados != Função", 2026-12-11): quem pergunta sobre uma árvore é
// função solta, não método. Um corpo por função — em header público cada TU emittingia cópia,
// e o alvo do core é flash limitado (ver tools/inline_body_weight.py).
auto expr_is_number(const Expr& e, const NumValue& v) -> bool {
    return e.op == Expr::Op::Number && e.num() == v;
}

auto expr_is_zero(const Expr& e) -> bool {
    return e.op == Expr::Op::Number && e.num() == NumValue{std::int64_t{0}};
}

auto expr_is_one(const Expr& e) -> bool {
    return e.op == Expr::Op::Number && e.num() == NumValue{std::int64_t{1}};
}

auto expr_is_neg_one(const Expr& e) -> bool {
    return e.op == Expr::Op::Number && e.num() == NumValue{std::int64_t{-1}};
}

auto expr_is_var(const Expr& e, std::string_view n) -> bool {
    return e.op == Expr::Op::Variable && e.name() == n;
}

auto expr_as_var(const Expr& e) -> Var {
    return e.op == Expr::Op::Variable ? Var(e.sym_id()) : Var();
}


// Adaptadores de posse: a árvore normalmente é um UExpr; entregar a referência certa aqui
// (uma vez) evita espalhar `*e` pelos call sites.
auto expr_is_number(const UExpr& e, const NumValue& v) -> bool { return e && expr_is_number(*e, v); }
auto expr_is_zero(const UExpr& e) -> bool { return e && expr_is_zero(*e); }
auto expr_is_one(const UExpr& e) -> bool { return e && expr_is_one(*e); }
auto expr_is_neg_one(const UExpr& e) -> bool { return e && expr_is_neg_one(*e); }
auto expr_is_var(const UExpr& e, std::string_view n) -> bool { return e && expr_is_var(*e, n); }
auto expr_as_var(const UExpr& e) -> Var { return e ? expr_as_var(*e) : Var(); }

auto SameVar(const Expr& a, const Expr& b) -> bool {
    return a.op == Expr::Op::Variable && b.op == Expr::Op::Variable
        && a.sym_id() != kNoSymbol && a.sym_id() == b.sym_id();
}

}  // namespace algebra
