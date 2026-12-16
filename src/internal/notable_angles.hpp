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

// Marca TRG-03 forward: residue é u ∈ [0, período) já reduzido pelo consumidor (período em
// unidades de π: sen/cos = 2, tan = 1 — o cálculo do resíduo PERMANECE no consumidor porque os
// guardas de overflow diferem entre sítios e unificá-los seria mudança de comportamento).
// Marcas: sen/cos {0,½,1,³⁄₂}(mod 2) → {0,1,0,−1}; tan {0,¼,¾}(mod 1) → {0,1,−1}.
// Fora das marcas (polos, sextos, quintos…) => nullopt: ausência, jamais palpite/infinito.
std::optional<Expression> pi_special_at(FnKind kind, const Rational& residue);

// Linha EXPLÍCITA crua (sem flip de ramo), chaveada no ARGUMENTO original: hoje arccos(-1)=π e
// arccos(-1/2)=2π/3 — arccos não é ímpar, então essas linhas não podem nascer de flip.
// Devolve o múltiplo racional de π (num, den); zero ⇒ numeral zero (arccos(1)=0 mora aqui também).
std::optional<std::pair<long long, long long>> inverse_raw_row(FnKind kind,
                                                               const Expression& arg);

// Linha do RAMO PRINCIPAL, chaveada na MAGNITUDE positiva (o consumidor faz o flip de sinal em
// funções ímpares ANTES de consultar). Chave = coeff × √radicand na forma canônica da casa:
// radicand 0 ⇒ racional puro; radicand > 0 ⇒ sqrt(number(radicand)), com coeff 1 em forma nua.
// Magnitudes fora das linhas (√3 em arcsin, 1/3, símbolos…) => nullopt.
std::optional<std::pair<long long, long long>> inverse_mag_row(FnKind kind,
                                                               const Expression& magnitude);

}  // namespace internal
}  // namespace symmath