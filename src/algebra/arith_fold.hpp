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

/**
 * @details Testa se um símbolo não aparece livre em uma expressão.
 * @param expr Expressão varrida.
 * @param var Símbolo pesquisado.
 * @return true quando var não aparece livre.
 */
bool free_of(const Expression& expr, const Expression& var);

/**
 * @details Substitui puramente estruturalmente um símbolo por uma forma.
 * @param expr Expressão substituída.
 * @param var Símbolo substituído.
 * @param replacement Forma substituta.
 * @return Expressão com cada símbolo de identidade igual a var substituído.
 */
Expression subst_var(const Expression& expr, const Expression& var, const Expression& replacement);

/**
 * @details Dobra exatamente uma árvore já avaliada sem aproximar.
 * @param expr Árvore dobrada.
 * @return Forma exata dobrada; partes não exatas permanecem inalteradas.
 * @note Na dobra aditiva, termos semelhantes fundem por canonicalização polinomial, com resíduos O(...) preservados pela absorção de série.
 */
Expression fold_exact(const Expression& expr);

/**
 * @details Aplica a identidade W(u·e^u) = u com guarda de faixa exata.
 * @param kind LambertW ou LambertWm1.
 * @param children Argumentos da função.
 * @return u quando padrão e faixa são decididos; nullopt fora do padrão ou da faixa.
 */
std::optional<Expression> lambert_self_identity(FnKind kind,
                                                const std::vector<Expression>& children);

/**
 * @details Dobra potências de base racional com expoente racional exato provado.
 * @param expr Expressão percorrida.
 * @return Expressão com potências perfeitas dobradas; não dobra potências imperfeitas ou base negativa com índice par.
 */
Expression fold_rational_powers(const Expression& expr);

/**
 * @details Dobra exatamente a soma de uma lista de termos.
 * @param terms Termos somados.
 * @return Soma dobrada exata.
 */
Expression fold_sum(const std::vector<Expression>& terms);
/**
 * @details Dobra exatamente o produto de uma lista de fatores.
 * @param factors Fatores do produto.
 * @return Produto dobrado exato, preservando fatores não exatos.
 */
Expression fold_product(const std::vector<Expression>& factors);
/**
 * @details Dobra exatamente uma potência quando seu valor é exato.
 * @param expr Nó de potência a dobrar.
 * @return Valor dobrado ou o nó preservado quando não é exato.
 */
Expression fold_pow(const Expression& expr);

/**
 * @details Obtém o expoente racional de um nó Pow.
 * @param factor Fator consultado.
 * @return Expoente quando Pow com expoente racional exato; nullopt para não-Pow.
 */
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

/**
 * @details Normaliza recursivamente os filhos de Add, Mul e Pow aplicando uma regra ao próprio nó reconstruído.
 * @param root Raiz a normalizar.
 * @param self_rule Regra aplicada ao próprio nó já reconstruído.
 * @return Árvore normalizada, com a saída da regra substituindo o nó quando ela produz valor.
 */
Expression normalize_container(const Expression& root, ContainerSelfRule self_rule);

/**
 * @details Avalia exatamente uma expressão em um ponto por substituição e dobra.
 * @param expr Expressão avaliada.
 * @param var Variável substituída.
 * @param point Valor de avaliação.
 * @return Melhor esforço exato de fold_exact(subst_var(expr, var, point)).
 */
Expression eval_at(const Expression& expr, const Expression& var, const Expression& point);

/**
 * @details Multiplica um corpo por um multiplicador exato.
 * @param coeff Multiplicador exato.
 * @param body Corpo multiplicado.
 * @return Produto com números dobrados em um único nó Mul.
 */
Expression scale_by(const Expression& coeff, const Expression& body);

// Fusão de potências da MESMA base numa lista de fatores — DONO ÚNICO do agrupamento.
// `sum_exponents` decide como somar expoentes (fold_exact no fold_product; expand no
/**
 * @details Funde potências da mesma base numa lista de fatores segundo a regra de soma indicada.
 * @param factors Fatores do produto.
 * @param sum_exponents Regra de soma de expoentes.
 * @param preserve_mul_base Se true, preserva Pow de base Mul sem fusão.
 * @param absorb_unitary_fractions Se true, absorve frações unitárias em grupo Pow.
 * @param fold_result Se true, dobra cada fator final.
 * @return Fatores fundidos quando há fusão; nullopt quando nada funde.
 * @note Com preserve_mul_base, um fator nu só funde se já há grupo Pow da base (guarda do
 * provador de resíduo do ODE — Riccati). Com absorb_unitary_fractions, 1/n e -1/n absorvem-se
 * em grupo Pow de base n. Com fold_result, cada fator final passa por fold_exact; sem ela,
 * expoente 0 sai do produto e expoente 1 vira base nua. Sem fusão, devolve `factors`.
 */
std::optional<std::vector<Expression>> merge_power_factors(
    const std::vector<Expression>& factors,
    const std::function<std::optional<Expression>(const Expression&, const Expression&)>& sum_exponents,
    bool preserve_mul_base, bool absorb_unitary_fractions, bool fold_result);

/**
 * @details Funde potências da mesma base sem as guardas de expand.
 * @param factors Fatores do produto.
 * @return Fatores fundidos; entrada preservada quando nada funde.
 */
std::vector<Expression> merge_same_base_powers(const std::vector<Expression>& factors);

}  // namespace calc_detail
}  // namespace symmath
