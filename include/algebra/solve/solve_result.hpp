#pragma once
// ── Solve result vocabulary — PUBLIC contract ─────────────────────────────────
// Promoted out of solve_detail.hpp (TODO_PRIORITARIO.md P1/P2): solve() RETURNS
// these types, so they are the API surface, not implementation detail. The
// solving machinery stays private; the result does not.
#include <algebra/solve/root_store.hpp>

#include <cstddef>
#include <string_view>
#include <utility>

namespace algebra {

// ── Result ────────────────────────────────────────────────────────────────────

enum class SolveStatus { Finite, All, None, Partial, Unknown };

// The solving method as CODE, never prose: diagnostics are enums, and display
// names are the reporting layer's job (to_string below is the name table).
enum class SolveMethod {
    Unknown,               // not determined yet
    Identity,              // equation holds/fails identically
    Constant,              // no variable involved
    NotPolynomial,         // outside the polynomial family
    Linear,
    Quadratic,             // exact quadratic formula
    QuadraticSymbolic,     // symbolic coefficients reached the quadratic tier
    DegenerateQuadratic,   // leading coefficient vanished (a = 0)
    QuadraticIrrational,   // irrational roots (numeric form)
    RationalRoot,          // found by the rational-root theorem
    NoRationalRoots,       // searched, nothing found
    SymbolicCoefficients,  // no parametric formula available
    BeyondCardanoFerrari,  // real coefficients, degree past the closed forms
    CoefficientOverflow,   // coefficients cannot scale into int64
    Cubic,                 // Cardano
    DegenerateCubic,       // a = 0 or overflow fallback
    Quartic,               // Ferrari
    DegenerateQuartic,     // a = 0 or overflow fallback
    ContentGcdDividedOut,  // content GCD divided out; roots assume content != 0
};

#ifdef ALGEBRA_NO_REPORT
inline auto to_string(SolveMethod) -> std::string_view { return {}; }
#else
// Display name of a method code — reporting layer only; never parsed back.
[[nodiscard]] auto to_string(SolveMethod m) -> std::string_view;
#endif

// Roots cross the boundary as POINTER + LEN — no container is part of the API.
// The storage lives in root_store.hpp (one fixed-array backend, ours; TODO_PRIORITARIO.md P3).
//
// DADOS PUROS ("Dados != Função", 2026-12-11): este struct guarda o resultado e nada mais.
// Toda consulta é função livre declarada aqui e definida em src/core/solve/solve_result.cpp —
// corpo de método em header público é cobrado POR TU, e no alvo bare-metal lentidão se paga
// com ROM economizada, não com velocidade perdida.
struct SolveResult {
    SolveStatus status = SolveStatus::Unknown;
    SolveMethod method = SolveMethod::Unknown;
    detail::solve::RootStore roots;   // armazenamento delimitado das raízes
};

[[nodiscard]] auto solve_root_count(const SolveResult& r) noexcept -> std::size_t;
[[nodiscard]] auto solve_roots_refused(const SolveResult& r) noexcept -> bool;

// Empréstimo (contrato: i < solve_root_count()).
[[nodiscard]] auto solve_root_at(const SolveResult& r, std::size_t i) noexcept -> const Expr*;
[[nodiscard]] auto solve_root_at(SolveResult& r, std::size_t i) noexcept -> Expr*;

// Lado produtor: move uma raiz para dentro; RECUSA (marcada em solve_roots_refused) quando
// o armazém está cheio — nunca descarte silencioso.
auto solve_add_root(SolveResult& r, UExpr e) -> bool;

// Libera o slot i para o chamador (mesclagens resultado-resultado), preservando a ordem.
[[nodiscard]] auto solve_take_root(SolveResult& r, std::size_t i) -> UExpr;

// Verdadeiro quando o solver decidiu algo (status != Unknown): "resolveu" não é
// "encontrou raiz".
[[nodiscard]] auto solve_is_solved(const SolveResult& r) -> bool;

}  // namespace algebra
