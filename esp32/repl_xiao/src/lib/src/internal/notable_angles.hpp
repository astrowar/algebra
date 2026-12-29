// notable_angles.hpp — DONA ÚNICA dos valores exatos em ângulos notáveis (TRG-03 + inversas).
//
// [GAP-AX/SHC-088] Antes desta unidade a tabela-de-valores-notáveis tinha TRÊS donos dispersos:
// a pi-table internal/trig_identities.cpp (motor de identidades), o espelho com arc_row em
// calculus/calc_detail.cpp e os pontos-em-zero via num_detail → internal/fn_catalog.cpp. Esta
// unidade passa a deter OS DADOS relacionais não-nulos: as marcas racionais de sen/cos/tan sobre
// múltiplos racionais de π (TRG-03) e as linhas das inversas no ramo principal. Os consumidores
// (trig_identities, calc_detail) tornam-se camadas delegantes finas: mantêm O PRÓPRIO leitor do
// ângulo (pi_coefficient/pi_angle + resíduo — guardas de recursos distintas por sítio, preservadas
// de propósito) e consultam cá apenas marca→valor e linha→múltiplo-de-π.
//
// Division of labor com vizinhos (sem sobreposição de dado):
//   * internal/fn_catalog.cpp  → valores em ZERO (NotableAtZero) e log(1) — continua dona;
//   * esta unidade             → valores fora-de-zero em c·π e inversas principais — dona nova;
//   * nenhum consumidor duplica técnica: quem foge das tabelas devolve AUSÊNCIA honesta.
//
// NÃO é API pública: vive em src/internal/ (precedente internal/fn_catalog.hpp). Autocontido
// quanto a dependências (core + poly_canon, ambos canonical-kernel), como fn_catalog.hpp.
// FAIL-CLOSED: kind sem linha devolve nullopt — idêntico ao default:nullopt dos if-chains que
// estas tabelas substituíram; comportamento-publicado preservado byte-a-byte (drift-zero medido).
#pragma once

#include <optional>
#include <utility>

#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {
namespace internal {

/**
 * @details Devolve o valor exato de sen, cos ou tan num múltiplo racional de π, quando a marca é tabelada.
 * @param residue Resíduo u já reduzido ao período, em unidades de π.
 * @return Valor exato da função, ou std::nullopt fora das marcas (polos e ângulos não tabelados).
 */
std::optional<Expression> pi_special_at(FnKind kind, const Rational& residue);

/**
 * @details Busca a linha crua de uma função inversa sobre o argumento original, sem flip de ramo.
 * @param arg Argumento original a consultar.
 * @return Múltiplo racional (num, den) de π, ou std::nullopt quando não há linha crua.
 */
std::optional<std::pair<long long, long long>> inverse_raw_row(FnKind kind,
                                                               const Expression& arg);

/**
 * @details Busca a linha do ramo principal de uma função inversa pela magnitude positiva do argumento.
 * @param magnitude Magnitude positiva, na forma canônica coeff·√radicand.
 * @return Múltiplo racional (num, den) de π, ou std::nullopt quando a magnitude está fora das linhas.
 */
std::optional<std::pair<long long, long long>> inverse_mag_row(FnKind kind,
                                                               const Expression& magnitude);

}  // namespace internal
}  // namespace symmath
