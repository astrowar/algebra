// ── Walks for <algebra/expr/expr.hpp>: clone and the structural walks ──────────
// Companion TU to expr_ops.cpp (factories/destructor/printing). These four are
// the iterative tree WALKS — separated so each TU stays inside the line gate.
#include <algebra/expr/expr.hpp>

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

namespace algebra {

// ── Tree operations ────────────────────────────────────────────────────────────

// Iterative (stack-safe) deep copy: same reason as the destructor.
auto Expr::clone() const -> UExpr {
    auto root = std::make_unique<Expr>();
    std::vector<std::pair<const Expr*, Expr*>> work;
    work.emplace_back(this, root.get());
    while (!work.empty()) {
        const auto [src, dst] = work.back();
        work.pop_back();

        dst->op = src->op;
        if (src->extra) {
            dst->extra = std::make_unique<Extra>();
            dst->num() = src->num();
            dst->extra->sym = src->extra->sym;  // ids are values: shared trivially
            for (const auto& a : src->args()) {
                dst->args().push_back(std::make_unique<Expr>());
                work.emplace_back(a.get(), dst->args().back().get());
            }
        }
        if (src->lhs) {
            dst->lhs = std::make_unique<Expr>();
            work.emplace_back(src->lhs.get(), dst->lhs.get());
        }
        if (src->rhs) {
            dst->rhs = std::make_unique<Expr>();
            work.emplace_back(src->rhs.get(), dst->rhs.get());
        }
    }
    return root;
}

// Identidades DISTINTAS das variáveis da árvore, em ordem alfabética de nome (a ordem é a
// mesma convenção de prioridade do resto da biblioteca). Escrita no buffer do chamador:
// devolve quantas existem, escrevendo no máximo `cap` — truncamento visível, nunca mudo.
// Iterativo (seguro em árvores profundas) e SEM alocação: o core não constrói texto para
// responder isto (CORE_TEXT_INVENTORY.md §G).
auto expr_free_symbols(const Expr& root, SymbolId* out, std::size_t cap) -> std::size_t {
    if (!out || cap == 0) return 0;
    std::vector<std::pair<SymbolId, std::string_view>> seen;   // id -> nome (ordena abaixo)
    std::vector<const Expr*> stack;
    stack.push_back(&root);
    auto note = [&seen](SymbolId id) {
        for (const auto& [known, _n] : seen)
            if (known == id) return;
        seen.emplace_back(id, name_of(id));
    };
    while (!stack.empty()) {
        const Expr* e = stack.back();
        stack.pop_back();
        switch (e->op) {
            case Expr::Op::Variable: note(e->sym_id()); break;
            case Expr::Op::Neg:      stack.push_back(e->lhs.get()); break;
            case Expr::Op::Add:
            case Expr::Op::Sub:
            case Expr::Op::Mul:
            case Expr::Op::Div:
            case Expr::Op::Pow:
                stack.push_back(e->lhs.get());
                stack.push_back(e->rhs.get());
                break;
            case Expr::Op::Apply:  for (const auto& a : e->args()) stack.push_back(a.get()); break;
            case Expr::Op::Number: break;
        }
    }
    std::sort(seen.begin(), seen.end(),
              [](const auto& a, const auto& b) { return a.second < b.second; });
    const std::size_t total = seen.size();
    const std::size_t written = total < cap ? total : cap;
    for (std::size_t i = 0; i < written; ++i) out[i] = seen[i].first;
    return total;                    // > cap ⇒ truncado (o chamador vê)
}

auto expr_has_free_variables(const Expr& root) -> bool {
    std::vector<const Expr*> stack{&root};
    while (!stack.empty()) {
        const Expr* e = stack.back();
        stack.pop_back();
        switch (e->op) {
            case Expr::Op::Variable: return true;
            case Expr::Op::Neg:      stack.push_back(e->lhs.get()); break;
            case Expr::Op::Add:
            case Expr::Op::Sub:
            case Expr::Op::Mul:
            case Expr::Op::Div:
            case Expr::Op::Pow:
                stack.push_back(e->lhs.get());
                stack.push_back(e->rhs.get());
                break;
            case Expr::Op::Apply:  for (const auto& a : e->args()) stack.push_back(a.get()); break;
            case Expr::Op::Number: break;
        }
    }
    return false;
}

// Forma de APRESENTAÇÃO: decodifica identidades em nomes. Quem precisa de texto pede aqui.
auto expr_free_variable_names(const Expr& e) -> std::vector<std::string> {
    // Teto generoso e honesto: acima dele o chamador recebe menos nomes e o retorno diz
    // quantas havia — o mesmo contrato do resto da camada numérica.
    std::vector<SymbolId> buf(kMaxInternedSymbols > 512 ? 512 : kMaxInternedSymbols);
    const std::size_t total = expr_free_symbols(e, buf.data(), buf.size());
    std::vector<std::string> out;
    out.reserve(total < buf.size() ? total : buf.size());
    for (std::size_t i = 0; i < buf.size() && i < total; ++i)
        out.emplace_back(name_of(buf[i]));
    return out;
}


// True when the tree is deeper than the recursive passes can safely walk.
// Every value-producing transform recurses one frame per level, so the entry
// points ask this once and refuse (input returned unchanged / refusal reported)
// instead of running the stack out. The walk stops as soon as the ceiling is
// exceeded, so the check itself is O(cap + nodes visited).
auto expr_too_deep(const Expr& root, int cap) -> bool {
    if (cap <= 0) return true;
    std::vector<std::pair<const Expr*, int>> stack;
    stack.emplace_back(&root, 1);
    while (!stack.empty()) {
        const auto [e, d] = stack.back();
        stack.pop_back();
        if (d > cap) return true;
        const int nd = d + 1;
        switch (e->op) {
            case Expr::Op::Neg:
                stack.emplace_back(e->lhs.get(), nd);
                break;
            case Expr::Op::Add:
            case Expr::Op::Sub:
            case Expr::Op::Mul:
            case Expr::Op::Div:
            case Expr::Op::Pow:
                stack.emplace_back(e->lhs.get(), nd);
                stack.emplace_back(e->rhs.get(), nd);
                break;
            case Expr::Op::Apply:
                for (const auto& a : e->args()) stack.emplace_back(a.get(), nd);
                break;
            case Expr::Op::Number:
            case Expr::Op::Variable:
                break;
        }
    }
    return false;
}

// Longest root-to-leaf path (1 for a leaf). Iterative, and capped at
// kMaxReportedDepth so a pathological tree still answers in bounded work.
auto expr_depth(const Expr& root) -> int {
    int best = 0;
    std::vector<std::pair<const Expr*, int>> stack;
    stack.emplace_back(&root, 1);
    while (!stack.empty()) {
        const auto [e, d] = stack.back();
        stack.pop_back();
        if (d > best) best = d;
        if (d >= kMaxReportedDepth) continue;   // capped, not truncated silently
        const int nd = d + 1;
        switch (e->op) {
            case Expr::Op::Neg:      stack.emplace_back(e->lhs.get(), nd); break;
            case Expr::Op::Add:
            case Expr::Op::Sub:
            case Expr::Op::Mul:
            case Expr::Op::Div:
            case Expr::Op::Pow:
                stack.emplace_back(e->lhs.get(), nd);
                stack.emplace_back(e->rhs.get(), nd);
                break;
            case Expr::Op::Apply:    for (const auto& a : e->args()) stack.emplace_back(a.get(), nd); break;
            case Expr::Op::Number:
            case Expr::Op::Variable: break;
        }
    }
    return best;
}
auto expr_too_deep(const UExpr& e, int cap) -> bool {
    return e && expr_too_deep(*e, cap);
}

auto expr_depth(const UExpr& e) -> int {
    return e ? expr_depth(*e) : 0;      // sem árvore: profundidade zero (folha vazia)
}

// Adaptadores de posse por PONTEIRO: a árvore aparece com frequência como `const Expr*`
// (filho de nó, valor de mapa). Entregar aqui evita um `*` em cada call site.
auto expr_depth(const Expr* e) -> int { return e ? expr_depth(*e) : 0; }

auto expr_free_variables(const Expr* e) -> std::vector<std::string> {
    return e ? expr_free_variable_names(*e) : std::vector<std::string>{};
}

auto expr_free_symbols(const UExpr& e, SymbolId* out, std::size_t cap) -> std::size_t {
    return e ? expr_free_symbols(*e, out, cap) : 0;
}

auto expr_free_symbols(const Expr* e, SymbolId* out, std::size_t cap) -> std::size_t {
    return e ? expr_free_symbols(*e, out, cap) : 0;
}

auto expr_has_free_variables(const UExpr& e) -> bool { return e && expr_has_free_variables(*e); }
auto expr_has_free_variables(const Expr* e) -> bool { return e && expr_has_free_variables(*e); }

auto expr_free_variable_names(const UExpr& e) -> std::vector<std::string> {
    return e ? expr_free_variable_names(*e) : std::vector<std::string>{};
}

auto expr_free_variable_names(const Expr* e) -> std::vector<std::string> {
    return e ? expr_free_variable_names(*e) : std::vector<std::string>{};
}

}  // namespace algebra
