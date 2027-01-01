// Constantes de EXIBIÇÃO do mundo aproximado (a classe Numeric legada foi
// removida: o payload vive em NumericValue, core/numeric_facade.hpp).
// [PAYLOAD] formato do mundo aproximado NA AST (ilha D29). Dono de número operável:
// core/numeric_core.hpp [FACADE] — ver docs/api_map.md.
//
// Tensão registrada (D29): o núcleo deste CAS é EXATO por decisão (racionais arbitrários, comparação
// exata, sem arrendondamento silencioso). Um calculador, porém, precisa mostrar `0.5` e medir erro —
// então o aproximado existe, mas como TIPO DISTINTO e opt-in, não como mistura dentro de `Rational`.
//
// Regras que mantêm a fronteira honesta:
//   * conversão é sempre EXPLÍCITA: nada de `double` virando expressão implicitamente;
//   * comparações levam tolerância explícita — `==` entre dois `Numeric` seria mentira, pois
//     0.1 + 0.2 != 0.3 em binário;
//   * `Numeric` nunca entra em operação exata: quem tentar recebe motivo estruturado, não resultado
//     contaminado.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/machine_precision.hpp"   // PONTO ÚNICO da precisão: defaults derivados da config

#include <cmath>
#include <cstddef>
#include <limits>
/* [PORT-Msvc] to_string() devolve std::string, mas o cabecalso so includia <string_view>: sob MSVC
 * (que nao traz <string> transitivamente por <string_view>) a superficie publica nao compilava —
 * medido: error C2039 'string': nao é um membro de 'std'. Declaração exige a declaração. */
#include <string>
#include <string_view>

namespace symmath {

// Constantes legíveis em vez de números mágicos espalhados.
// kDefaultTolerance permanece como o valor do MUNDO DE REFERÊNCIA (binary64) para compatibilidade;
// quem consulta tolerância EFETIVA usa machine_default_tolerance() (config viva — ponto único).
inline constexpr double kDefaultTolerance = 1e-12;
inline constexpr double kDisplayDecimals = 6;
/* [PORT-Msvc] Casas decimais como INTEIRO: to_string(unsigned) recebe um inteiro, e passar a constante
 * double disparava C4244 (possível perda) — sob /WX isso derruba o build. A constante double fica por
 * compatibilidade; quem formata usa esta, sem conversão silenciosa em lugar nenhum. */
inline constexpr unsigned kDisplayDecimalPlaces = 6u;

}  // namespace symmath
