// arith_fold.hpp — núcleo de DOBRA EXATA (aritmética básica), módulo de aritmética.
//
// NÃO é API pública: vive sob src/algebra/ e é consumido por calculus via calc_detail.hpp
// (que o reexporta). Relocado de src/calculus/calc_detail.cpp: dobra exata é aritmética
// básica, não cálculo — pertence aqui junto de expand/simplify/structural.
//
// Dobra numérica: proibida. fold_exact/eval_at só produzem formas quando o resultado é
// EXATO (aritmética racional, potências inteiras exatas, pontos notáveis {sin 0, cos 0,
// exp 0, log 1}); o que não reduz exatamente permanece como estrutura — ausência honesta,
// nunca palpite. fold_fn permanece local a arith_fold.cpp (identidades trigonométricas).
#pragma once

#include <functional>
#include <optional>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {
namespace calc_detail {

// true quando `var` NÃO aparece livre em `expr` (varredura estrutural pura).
bool free_of(const Expression& expr, const Expression& var);

// Substituição puramente estrutural: cada símbolo com a identidade de `var` vira `replacement`.
Expression subst_var(const Expression& expr, const Expression& var, const Expression& replacement);

// Dobra exata de uma árvore já avaliada: funde racionais, aplica identidades aditivas/multiplicativas,
// potências de base racional com expoente inteiro e pontos notáveis de Fn. O que não é exato
// permanece inalterado (nunca aproxima).
// [INT-04] Na dobra ADITIVA há também fusão de termos semelhantes por canonicalização polinomial:
// x+x -> 2x, x²+x² -> 2x², 2x+3x -> 5x; resíduos O(...) e formas não-canonicalizáveis seguem
// deduplicados estruturalmente (a absorção assintótica O(x²)+O(x²) = O(x²) é contrato —
// docs/TODO.md §INT-PAR / docs/trace_design.md §4).
Expression fold_exact(const Expression& expr);

// [LAMBERT] Identidade própria W(u·e^u) = u com guarda de faixa por aritmética exata
// (u racional literal: W_0 exige u ≥ −1, W_−1 exige u ≤ −1). nullopt fora do padrão
// ou da faixa. Usada por fold_fn e por identity_transform (simplify).
std::optional<Expression> lambert_self_identity(FnKind kind,
                                                const std::vector<Expression>& children);

// [A2] Dobra de potências de base RACIONAL com expoente RACIONAL exato (4^(1/2) -> 2,
// 8^(1/3) -> 2, (1/4)^(1/2) -> 1/2, (-8)^(1/3) -> -2): percurso bottom-up que só substitui
// um nó Pow quando num_detail::exact_power/exact_rational_power PROVA o valor (raiz n-ésima
// inteira auto-conferida; base negativa só com índice ímpar — ramo real). Expoentes na forma
// do parser (1/2 = mul(1, pow(2,-1))) são lidos como racional literal. Não dobra o que não é
// potência perfeita (2^(1/2) fica) nem base negativa com índice par (ramo complexo: A4/A5).
Expression fold_rational_powers(const Expression& expr);

// Folds por cabeça (chamados por fold_exact; uso geral quando só a cabeça Add/Mul/Pow é
// necessária — ex.: soma de expoentes em integrate.cpp usa fold_sum direto, sem montar Add).
Expression fold_sum(const std::vector<Expression>& terms);
Expression fold_product(const std::vector<Expression>& factors);
Expression fold_pow(const Expression& expr);

// Expoente RACIONAL de um nó Pot (u^e com e racional exato); nullopt para não-Pot. Única leitura
// de expoente do módulo — consumida pela dobra de produto e pelas linhas de integração.
std::optional<Rational> rational_exponent_of(const Expression& factor);

// Percorrido POST-ORDER COMUM dos normalizadores estruturais (colapso de torres no
// integrate, base-de-potências no trigpow): reconstrói SOMENTE Add/Mul/Pow, processa os filhos
// antes e tenta `self_rule` sobre o PRÓPRIO nó já reconstruído (filhos canônicos). O retorno da
// regra substitui o nó sem novo sweep aqui — quem chama decide se renormaliza o resultado.
// [ROM-08b] The rule is a plain function pointer with no context: both current callers pass
// capture-less functions, so no std::function type-erasure state is instantiated on this path.
// A capturing caller must keep its state alive for the whole call; if one ever appears, that site
// keeps its own wrapper rather than re-introducing allocation here.
using ContainerSelfRule = std::optional<Expression> (*)(const Expression&);

Expression normalize_container(const Expression& root, ContainerSelfRule self_rule);

// eval_at(e, x, p) == fold_exact(subst_var(e, x, p)): melhor esforço EXATO de avaliar em p.
// Quem precisa de garantia checava o resultado (ex.: try_rational() em coeficientes de série).
Expression eval_at(const Expression& expr, const Expression& var, const Expression& point);

// Multiplica `body` pelo multiplicador exato `coeff`, dobrando números num único nó Mul.
Expression scale_by(const Expression& coeff, const Expression& body);

// Fusão de potências da MESMA base num produto (chamado por fold_product): b^e1·b^e2 →
// b^(e1+e2), com expoentes GERAIS (simbólicos/complexos). Retorna os fatores inalterados
// quando nenhuma fusão acontece. Soma de expoentes que não dobra mantém os fatores separados.
std::vector<Expression> merge_same_base_powers(const std::vector<Expression>& factors);

}  // namespace calc_detail
}  // namespace symmath
