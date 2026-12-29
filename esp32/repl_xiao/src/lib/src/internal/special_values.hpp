#pragma once
// special_values.hpp — valores especiais exatos de Fn (sin(0), exp(0), π, inversas,
// ±infinito): candidatas REDUTORAS de simplify e de trig_id_node_rule.
// Extraído de trig_identities.cpp (não são identidades trigonométricas em geral).
#include <optional>

#include "symmath/core/constants.hpp"   // pi()
#include "symmath/core/expression.hpp"

namespace symmath {

/**
 * @details Constrói o múltiplo (num/den)·π na forma canônica da casa.
 * @return Numeral zero para num==0, pi() puro para num==den, senão produto do coeficiente por pi().
 */
Expression pi_scaled(long long num, long long den);

/**
 * @details Avalia valores especiais exatos e incondicionais de um nó de função com argumento numérico.
 * @return Valor especial dobrado, ou std::nullopt quando o nó não está tabelado.
 */
std::optional<Expression> special_value_rule(const Expression& node);
/**
 * @details Avalia sen, cos ou tan em múltiplos racionais de π com valor exato.
 * @return Valor exato, ou std::nullopt fora das marcas tabeladas.
 */
std::optional<Expression> pi_special_value_rule(const Expression& node);
/**
 * @details Avalia funções inversas trigonométricas em pontos notáveis do ramo principal.
 * @return Múltiplo racional de π, ou std::nullopt quando o argumento está fora das linhas tabeladas.
 */
std::optional<Expression> inverse_value_rule(const Expression& node);
/**
 * @details Devolve o valor de um tipo de função em ±∞, quando tabelado.
 * @return Valor estendido exato, ou std::nullopt fora da tabela (log(-∞), sin(±∞) e demais).
 */
std::optional<Expression> extended_fn_value(FnKind kind, ExtendedKind infinity);

/**
 * @details Devolve (±∞) elevado a um expoente racional, quando tabelado.
 * @return Potência estendida exata, ou std::nullopt para expoentes fracionários não negativos em -∞.
 */
std::optional<Expression> extended_pow_value(ExtendedKind base, const Rational& exponent);

/**
 * @details Avalia um nó de função cujo argumento é um infinito real estendido.
 * @return Valor estendido exato, ou std::nullopt quando o tipo de função não está tabelado para infinitos.
 */
std::optional<Expression> extended_value_rule(const Expression& node);
/**
 * @details Avalia tan(arctan x) como x, válido em todo R.
 * @return Argumento interno, ou std::nullopt quando o nó não é tan de arctan.
 */
std::optional<Expression> inverse_rule(const Expression& node);


/**
 * @details Calcula o resíduo exato de um racional módulo um período inteiro, em [0, período).
 * @return Resíduo, ou std::nullopt quando numerador ou denominador não cabem em long long.
 */
std::optional<Rational> periodic_residue(const Rational& value, int period);

}  // namespace symmath
