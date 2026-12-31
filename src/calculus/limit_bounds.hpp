// limit_bounds.hpp — folha de dependência: única declaração de limit_detail
// consumida por integrate.cpp (is_negative_infinity_bound). Mantém o TU fora
// de limit_detail.hpp (limit.hpp + poly_canon + failure.hpp); a definição
// continua em limit_detail.cpp, em symmath::limit_detail.
#pragma once

#include "symmath/core/expression.hpp"

namespace symmath {
namespace limit_detail {

// Borda -infinito em qualquer forma dobrada: Extended NegInfinity OU Mul com
// exatamente um fator +infinito e produto racional -1. Versão ÚNICA.
bool is_negative_infinity_bound(const Expression& bound);

}  // namespace limit_detail
}  // namespace symmath
