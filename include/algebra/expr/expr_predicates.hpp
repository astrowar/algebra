#pragma once
// ── Predicates over an Expr — FUNÇÕES LIVRES ("Dados != Função", 2026-12-11) ──────────
// Expr é REPRESENTAÇÃO: op + filhos + payload numérico. Quem PERGUNTA sobre a árvore são
// funções soltas, não métodos — é a forma que permite trocar a representação sem reescrever
// quem a consome, e mantém os corpos FORA deste header (corpo em header público é cobrado POR
// TU; o alvo do core é flash limitado — ver tools/inline_body_weight.py).
//
// Incluído pelo fim de expr.hpp (precisa do tipo completo, como expr_print.hpp).
#include <algebra/expr/expr.hpp>

#include <cstddef>
#include <string_view>

namespace algebra {

[[nodiscard]] auto expr_is_number(const Expr& e, const NumValue& v) -> bool;
[[nodiscard]] auto expr_is_zero(const Expr& e) -> bool;
[[nodiscard]] auto expr_is_one(const Expr& e) -> bool;
[[nodiscard]] auto expr_is_neg_one(const Expr& e) -> bool;
[[nodiscard]] auto expr_is_var(const Expr& e, std::string_view n) -> bool;

// Handle opaco para a identidade DO NÓ quando ele É uma Variable, inválido caso contrário.
// Lógica externa passa por Var/SameVar: nome decodificado é apresentação (roadmap de variáveis
// indexadas X[i,j] em symbol_store.hpp).
[[nodiscard]] auto expr_as_var(const Expr& e) -> Var;

// Verdadeiro quando a árvore é mais profunda que o que os passeios recursivos percorrem com
// segurança: entradas perguntam UMA vez e recusam, em vez de gastar a pilha.
[[nodiscard]] auto expr_too_deep(const Expr& e, int cap = kMaxTransformDepth) -> bool;

// Caminho mais longo raiz→folha (1 numa folha), limitado em kMaxReportedDepth para que uma
// árvore patológica ainda responda com trabalho limitado.
[[nodiscard]] auto expr_depth(const Expr& e) -> int;

// Identidades DISTINTAS das variáveis da árvore, escritas no buffer do chamador — mesmo
// contrato de `to_string(NumValue…)`: escreve no máximo `cap`, e DEVOLVE quantas existem.
// Return > cap significa truncamento visível, nunca silencioso. O core não aloca texto para
// responder "quais símbolos aparecem" (CORE_TEXT_INVENTORY.md §G): identidade é o que o core
// tem; nome é apresentação e vive na fronteira (expr_print.hpp).
[[nodiscard]] auto expr_free_symbols(const Expr& e, SymbolId* out, std::size_t cap) -> std::size_t;

// Existe alguma variável na árvore? (A pergunta mais comum, sem payload nenhum.)
[[nodiscard]] auto expr_has_free_variables(const Expr& e) -> bool;

// ── Adaptadores de POSSE ───────────────────────────────────────────────────────────────
// A árvore quase sempre vive num UExpr (unique_ptr): pergunta-se a partir do ponteiro. These
// sobrecargas existem UMA vez (src/core/expr/expr_accessors.cpp) em vez de espalharem `*e`
// pelos call sites — e continuam sendo funções livres. Um UExpr nulo responde "não" (ou Var
// inválido): nunca um palpite.
[[nodiscard]] auto expr_is_number(const UExpr& e, const NumValue& v) -> bool;
[[nodiscard]] auto expr_is_zero(const UExpr& e) -> bool;
[[nodiscard]] auto expr_is_one(const UExpr& e) -> bool;
[[nodiscard]] auto expr_is_neg_one(const UExpr& e) -> bool;
[[nodiscard]] auto expr_is_var(const UExpr& e, std::string_view n) -> bool;
[[nodiscard]] auto expr_as_var(const UExpr& e) -> Var;
[[nodiscard]] auto expr_too_deep(const UExpr& e, int cap = kMaxTransformDepth) -> bool;
[[nodiscard]] auto expr_depth(const UExpr& e) -> int;
[[nodiscard]] auto expr_depth(const Expr* e) -> int;
[[nodiscard]] auto expr_free_variables(const UExpr& e) -> std::vector<std::string>;
[[nodiscard]] auto expr_free_symbols(const UExpr& e, SymbolId* out, std::size_t cap) -> std::size_t;
[[nodiscard]] auto expr_free_symbols(const Expr* e, SymbolId* out, std::size_t cap) -> std::size_t;
[[nodiscard]] auto expr_has_free_variables(const UExpr& e) -> bool;
[[nodiscard]] auto expr_has_free_variables(const Expr* e) -> bool;

}  // namespace algebra
