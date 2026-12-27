// num_detail.hpp — helpers privados do módulo numeric-solver (FASE 5b).
//
// NÃO é API pública: vive sob src/numeric/ e pertence à linha numeric-solver do manifesto.
// Concentra a mecânica que value/roots/integrate/sum/ode/optimize compartilham, sem segunda verdade:
//   * aritmética exata de racionais → internal/poly_canon (canon_rat_*);
//   * PONTOS NOTÁVEIS ÚNICOS → fn_notable_value() abaixo, consumida TAMBÉM por calculus
//     (calc_detail::notable_fn_value e limit_detail::fn_exact_value delegam para cá): pontos em
//     ZERO têm dona-única em internal/fn_catalog.cpp; valores fora-de-zero em ângulos notáveis
//     (TRG-03 + inversas) têm dona-única em internal/notable_angles.cpp ([GAP-AX/SHC-088]);
//     ambos os lados são camadas delegantes — nenhuma tabela é duplicada;
//   * avaliação EXATA em ponto racional (trajetória determinística: racionais, potências inteiras,
//     pontos notáveis) e amostragem double separada (método numérico vê AMOSTRAS, nunca provas).
//
// Dobra numérica na trajetória exata: proibida. O que não reduz exatamente devolve nullopt —
// ausência honesta, nunca palpite. A amostragem double serve métodos adaptativos cujas cotas são
// Estimated/Unknown por construção (D10/D29).
#pragma once

#include <optional>
#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/gaussian_value.hpp"   // [P1-a] trajetória Q(i): dona única do par
#include "symmath/numeric/value.hpp"         // NumericOptions (effective_digits)
#include "symmath/core/identifier.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {
namespace num_detail {

// DIGITIZAÇÃO DOUBLE ÚNICA de FnKind(kind) em arg (cmath + série de Taylor de Si):
// o núcleo que n_evaluate (fold_fn_trans) e numv_eval (transcendent) partilham — antes
// só o primeiro tinha tabela e o segundo recusava todo nó Fn. Tri-estado: Value (valor
// finito), Unsupported (Ei/PolyGamma/relacionais: fora da tabela), DomainError
// (log<=0, |arg|>1 em arcsin/arccos, resultado não-finito).
struct FnDigitization {
  enum class Status { Value, Unsupported, DomainError } status = Status::Unsupported;
  double value = 0.0;
};
/**
 * @details Digitaliza uma função FnKind em double para o argumento dado.
 * @param kind função a digitalizar.
 * @param arg argumento real.
 * @return FnDigitization com status Value, Unsupported ou DomainError.
 */
FnDigitization digitize_fn(FnKind kind, double arg);

/**
 * @details Digitaliza uma função bivariada FnKind em double.
 * @return FnDigitization com status Value, Unsupported ou DomainError para polo ou argumento fora do domínio.
 */
FnDigitization fn_double_2arg(FnKind kind, double a, double b);

/**
 * @details Calcula a função digamma psi(z) para z real fora dos polos.
 * @return Valor de psi(z), ou std::nullopt em polo de Gamma ou argumento não finito.
 */
std::optional<double> digamma_real(double z);

/**
 * @details Calcula a função trigamma psi1(z) para z real fora dos polos.
 * @return Valor de psi1(z), ou std::nullopt em polo de Gamma ou argumento não finito.
 */
std::optional<double> trigamma_real(double z);

/**
 * @details Calcula a função poligama psi_m(z) (m=0..10) para z real fora dos polos de Gamma.
 * @return Valor de psi_m(z), ou std::nullopt em polo, ordem fora de 0..10 ou argumento não finito.
 */
std::optional<double> polygamma_real(int order, double z);

/**
 * @details Devolve o valor exato racional de FnKind em um ponto notável.
 * @return Valor racional no catálogo demonstrável, ou std::nullopt fora do catálogo.
 */
std::optional<Rational> fn_notable_value(FnKind kind, const Rational& argument);

/**
 * @details Avalia exatamente a expressão em var=ponto usando aritmética racional.
 * @return Valor racional exato, ou std::nullopt para formas fora da trajetória exata.
 */
std::optional<Rational> eval_exact(const Expression& expr, const Expression& var,
                                   const Rational& point);

/**
 * @details Amostra a expressão em double em var=ponto.
 * @return Valor amostrado, mesmo não finito como sinal de singularidade, ou std::nullopt quando não amostrável.
 */
std::optional<double> sample_double(const Expression& expr, const Expression& var,
                                    const Rational& point);

/**
 * @details Amostra a expressão em double com símbolos parcialmente vinculados.
 * @param bindings pares símbolo-valor das coordenadas já vinculadas.
 * @return Valor amostrado, mesmo não finito, ou std::nullopt quando não amostrável.
 */
std::optional<double> sample_double_with(const Expression& expr, const Expression& var,
                                         const Rational& point,
                                         const std::vector<std::pair<Expression, Rational>>& bindings);

/**
 * @details Converte um double em representante racional com dígitos decimais.
 * @param digits casas decimais do representante.
 * @return Representante racional, ou std::nullopt para não finito ou magnitude fora do teto.
 */
std::optional<Rational> rational_of_double(double value, long long digits);

/**
 * @details Converte um racional em double quando o alcance permite.
 * @return Valor double, ou std::nullopt fora do alcance útil.
 */
std::optional<double> rational_to_double(const Rational& value);

/**
 * @details Calcula potência inteira exata de uma base racional.
 * @param exponent expoente inteiro, com |n| <= 64.
 * @return Potência exata, ou std::nullopt fora do teto de expoente ou de tamanho da base.
 */
std::optional<Rational> exact_power(const Rational& base, long long exponent);

/**
 * @details Calcula potência racional exata quando a raiz da base é exata.
 * @return Potência exata, ou std::nullopt quando a raiz não é exata ou fora do teto.
 */
std::optional<Rational> exact_rational_power(const Rational& base, const Rational& exponent);

/**
 * @details Lê uma entrada como função, convertendo igualdade em diferença.
 * @return Função correspondente, ou std::nullopt para entrada nula ou igualdade com lados diferentes de dois.
 */
std::optional<Expression> equation_as_function(const Expression& entry);

/**
 * @details Coleta os identificadores distintos dos nós Symbol da árvore.
 * @return Identificadores únicos em ordem pré-ordem determinística, vazios quando não há variável livre.
 */
std::vector<Identifier> free_symbol_ids(const Expression& expression);

/**
 * @details Avalia exatamente literais puros em Q(i).
 * @return Valor gaussiano exato, ou std::nullopt para formas fora da trajetória gaussiana.
 */
std::optional<GaussianValue> eval_gauss(const Expression& expression);

/**
 * @details Calcula os dígitos efetivos de NumericOptions.
 * @return Dígitos efetivos com piso 1 e teto da precisão de trabalho da máquina.
 */
long long effective_digits(const NumericOptions& options);

/**
 * @details Calcula 10 elevado a menos dígitos como racional exato.
 * @return Unidade decimal correspondente a digits casas.
 */
Rational decimal_unit(long long digits);

}  // namespace num_detail
}  // namespace symmath