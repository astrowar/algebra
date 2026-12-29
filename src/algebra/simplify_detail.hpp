// simplify_detail.hpp — camada PRIVADA compartilhada por polynomial/rational/simplify
// (módulo algebra-simplify-rational). Não é API pública.
//
// Tudo que envolve a forma canônica passa por internal/poly_canon: este arquivo apenas
// adapta a entrada/saída (Expression <-> CanonPoly) e adiciona as operações de nível
// polinômico/racional (renderização, razão de polinômios, gcd, avaliações exatas).
// Convencion de renderização (determinística): soma ordenada por grau total DECRESCENTE
// (empate: chave-átomo descendente); dentro do monômio, coeficiente primeiro e depois
// átomo^expoente em ordem crescente de chave.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "internal/poly_canon.hpp"

namespace symmath {
namespace algebra_detail {

// ÚNICO tipo de registro átomo→árvore: alias do CanonAtoms de poly_canon (sem segunda definição).
using AtomMap = CanonAtoms;

/**
 * @details Coleta os átomos expressionalmente presentes na árvore.
 * @param expr Árvore inspecionada.
 * @param budget Orçamento consumido.
 * @return Registro de átomos com suas chaves canônicas; nullopt quando o orçamento esgota.
 */
std::optional<AtomMap> collect_atoms(const Expression& expr, CanonBudget& budget);


/**
 * @details Converte um polinômio canônico em expressão usando o registro de átomos.
 * @param poly Polinômio canônico renderizado.
 * @param atoms Registro de átomos.
 * @return Expressão renderizada; nullopt quando algum átomo não está no registro.
 */
std::optional<Expression> render_poly(const CanonPoly& poly, const AtomMap& atoms);

/**
 * @details Testa se um monômio menciona um átomo.
 * @param mono Monômio consultado.
 * @param atom Átomo pesquisado.
 * @return true se algum fator do monômio usa o átomo.
 */
bool mono_mentions(const MonoKey& mono, AtomId atom);
/**
 * @details Obtém o expoente de um átomo em um monômio.
 * @param mono Monômio consultado.
 * @param atom Átomo cuja ocorrência é medida.
 * @return Expoente do átomo; -1 quando ausente.
 */
long long degree_in(const MonoKey& mono, AtomId atom);   // -1 quando ausente

/**
 * @details Testa se um polinômio é univariado em um átomo.
 * @param poly Polinômio consultado.
 * @param atom Átomo da variável.
 * @return true somente quando todo monômio usa no máximo esse átomo.
 */
bool poly_univariate_in(const CanonPoly& poly, AtomId atom);  // só `atom` aparece
/**
 * @details Testa se um polinômio canônico menciona um átomo.
 * @param poly Polinômio consultado.
 * @param atom Átomo pesquisado.
 * @return true se algum monômio menciona o átomo.
 */
bool poly_mentions(const CanonPoly& poly, AtomId atom);
/**
 * @details Obtém o grau máximo de um átomo em um polinômio canônico.
 * @param poly Polinômio consultado.
 * @param atom Átomo cuja ocorrência é medida.
 * @return Grau máximo do átomo; -1 quando ausente.
 */
long long poly_degree_in(const CanonPoly& poly, AtomId atom);   // -1 quando ausente

/**
 * @details Avalia um polinômio univariado exatamente em um racional.
 * @param poly Polinômio univariado.
 * @param atom Átomo da variável.
 * @param value Ponto de avaliação.
 * @param budget Orçamento consumido.
 * @return Valor exato; nullopt para monômio não univariado ou orçamento esgotado.
 */
std::optional<Rational> poly_eval_at(const CanonPoly& poly, AtomId atom,
                                     const Rational& value, CanonBudget& budget);

// --- Razão de polinômios num/den ---------------------------------------------------

struct RatFn {
  CanonPoly num;
  CanonPoly den;
};

/**
 * @details Converte uma expressão em razão de polinômios canônicos.
 * @param expr Expressão convertida.
 * @param assumptions Hipóteses usadas na conversão.
 * @param budget Orçamento consumido pela conversão.
 * @return RatFn quando a conversão é possível; nullopt fora do domínio ou sob esgotamento do orçamento.
 */
std::optional<RatFn> rf_from_expr(const Expression& expr, const Assumptions& assumptions,
                                  CanonBudget& budget);
/**
 * @details Soma duas razões de polinômios canônicos.
 * @param left Primeira razão.
 * @param right Segunda razão.
 * @param budget Orçamento consumido pela soma.
 * @return Razão soma quando possível; nullopt sob esgotamento do orçamento.
 */
std::optional<RatFn> rf_add(const RatFn& left, const RatFn& right, CanonBudget& budget);
/**
 * @details Multiplica duas razões de polinômios canônicos.
 * @param left Primeira razão.
 * @param right Segunda razão.
 * @param budget Orçamento consumido pelo produto.
 * @return Razão produto quando possível; nullopt sob esgotamento do orçamento.
 */
std::optional<RatFn> rf_mul(const RatFn& left, const RatFn& right, CanonBudget& budget);
/**
 * @details Calcula o recíproco de uma razão de polinômios canônicos.
 * @param fn Razão invertida.
 * @param budget Orçamento consumido pela inversão.
 * @return Razão com numerador e denominador trocados quando possível; nullopt sob esgotamento do orçamento.
 * @note Pré-condição: o numerador de fn não é zero.
 */
std::optional<RatFn> rf_reciprocal(const RatFn& fn, CanonBudget& budget);   // exige num != 0
/**
 * @details Eleva uma razão de polinômios canônicos a um expoente inteiro.
 * @param fn Razão elevada.
 * @param exponent Expoente inteiro aplicado.
 * @param budget Orçamento consumido pela potência.
 * @return Razão elevada quando possível; nullopt sob esgotamento do orçamento.
 */
std::optional<RatFn> rf_pow(const RatFn& fn, long long exponent, CanonBudget& budget);
/**
 * @details Testa se o denominador de uma razão de polinômios é o polinômio unitário.
 * @param fn Razão consultada.
 * @return true somente quando o denominador é 1.
 */
bool rf_den_is_one(const RatFn& fn);
/**
 * @details Cancela fatores comuns entre numerador e denominador de uma razão.
 * @param fn Razão reduzida.
 * @param budget Orçamento consumido.
 * @return Razão reduzida pelo gcd mônico quando há um átomo compartilhado e ambos são univariados nele; o próprio fn fora desse domínio.
 */
std::optional<RatFn> rf_reduce(const RatFn& fn, CanonBudget& budget);
/**
 * @details Converte uma razão de polinômios em expressão.
 * @param fn Razão convertida.
 * @param atoms Registro de átomos.
 * @return Expressão renderizada; nullopt quando algum átomo não está no registro.
 */
std::optional<Expression> rf_to_expr(const RatFn& fn, const AtomMap& atoms);

/**
 * @details Calcula o gcd mônico de dois polinômios univariados do mesmo átomo por Euclides.
 * @param a Polinômio da esquerda.
 * @param b Polinômio da direita.
 * @param budget Orçamento consumido.
 * @return Gcd mônico; nullopt quando os operandos estão fora do domínio ou ambos são zero.
 */
std::optional<CanonPoly> poly_gcd(const CanonPoly& a, const CanonPoly& b, CanonBudget& budget);

// --- Domínio ------------------------------------------------------------------------

/**
 * @details Coleta os denominadores estruturais de uma expressão em pré-ordem com deduplicação.
 * @param expr Árvore percorrida.
 * @param out Destino dos denominadores coletados.
 * @return Nenhum valor; bases de Pow com expoente inteiro negativo são acrescentadas sem duplicatas.
 */
void collect_denominators(const Expression& expr, std::vector<Expression>& out);

// Forma linear c*v + d extraída de um canon univariado; slope != 0 exigido.
struct LinearForm {
  Expression variable;
  Rational slope;
  Rational intercept;
};
/**
 * @details Extrai a forma linear de um polinômio canônico univariado em um átomo.
 * @param poly Polinômio canônico consultado.
 * @param atom Átomo da variável linear.
 * @param variable Expressão da variável linear.
 * @return LinearForm quando o polinômio é linear com inclinação não nula; nullopt caso contrário.
 */
std::optional<LinearForm> as_linear(const CanonPoly& poly, AtomId atom,
                                    const Expression& variable);
/**
 * @details Calcula a raiz de uma forma linear.
 * @param form Forma linear c*v + d.
 * @return Valor -intercept/slope.
 * @note Pré-condição: a inclinação da forma não é zero.
 */
Rational linear_root(const LinearForm& form);   // raiz -intercept/slope (form já valida slope!=0)

// --- [DES12-F] Recusa NOMEADA ----------------------------------------------------------
// Resultado rotulado com o motivo estruturado da operacao que o produziu. reason==nullptr quando
// a operacao concluiu dentro dos limites; caso contrario e um literal diagnostico ASCII que
// nomeia o sitio de recusa (canal FrontierReport.publico). Permite que as APIs *_report e as
// APIs puras antigas compartilhem UMA unica implementacao (fonte unica, sem logica duplicada):
// a API pura ignora `reason`, o report o carrega.
struct Tagged {
  Expression expr;
  FailureDetail reason = FailureDetail::None;
};

}  // namespace algebra_detail
}  // namespace symmath