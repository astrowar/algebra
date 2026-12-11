// ── Definitions for <algebra/solve/solve_result.hpp> e <algebra/solve/root_store.hpp> ──────
// "Dados != Função" (política 2026-12-11): SolveResult e RootStore são REPRESENTAÇÃO; as
// operações sobre eles vivem AQUI, uma vez. Motivo medido e não estilístico: corpo de método
// em header público é emitido POR TU que o inclui, e o alvo do core é flash limitado
// (ESP32) — lentidão se paga com ROM economizada, o contrário não tem preço.
#include <algebra/solve/solve_result.hpp>

#include <cassert>
#include <utility>

namespace algebra::detail::solve {

auto root_store_count(const RootStore& s) noexcept -> std::size_t { return s.n; }

auto root_store_refused(const RootStore& s) noexcept -> bool { return s.refused; }

auto root_store_at(const RootStore& s, std::size_t i) noexcept -> const Expr* {
    assert(i < s.n);   // o chamador passa por solve_root_count(), onde o teto vive
    return s.items[i].get();
}

auto root_store_at(RootStore& s, std::size_t i) noexcept -> Expr* {
    assert(i < s.n);
    return s.items[i].get();
}

auto root_store_add(RootStore& s, UExpr e) -> bool {
    if (s.n == kMaxRootStore) {
        s.refused = true;      // recusa informada, nunca descarte silencioso
        return false;
    }
    s.items[s.n] = std::move(e);
    ++s.n;
    return true;
}

auto root_store_take(RootStore& s, std::size_t i) -> UExpr {
    assert(i < s.n);
    UExpr out = std::move(s.items[i]);
    for (std::size_t k = i + 1; k < s.n; ++k) s.items[k - 1] = std::move(s.items[k]);
    --s.n;
    return out;
}

}  // namespace algebra::detail::solve

namespace algebra {

auto solve_root_count(const SolveResult& r) noexcept -> std::size_t {
    return detail::solve::root_store_count(r.roots);
}

auto solve_roots_refused(const SolveResult& r) noexcept -> bool {
    return detail::solve::root_store_refused(r.roots);
}

auto solve_root_at(const SolveResult& r, std::size_t i) noexcept -> const Expr* {
    return detail::solve::root_store_at(r.roots, i);
}

auto solve_root_at(SolveResult& r, std::size_t i) noexcept -> Expr* {
    return detail::solve::root_store_at(r.roots, i);
}

auto solve_add_root(SolveResult& r, UExpr e) -> bool {
    return detail::solve::root_store_add(r.roots, std::move(e));
}

auto solve_take_root(SolveResult& r, std::size_t i) -> UExpr {
    return detail::solve::root_store_take(r.roots, i);
}

auto solve_is_solved(const SolveResult& r) -> bool {
    return r.status != SolveStatus::Unknown;
}

}  // namespace algebra