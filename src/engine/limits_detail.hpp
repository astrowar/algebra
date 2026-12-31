// limits_detail.hpp — declarações internas do orçamento de memória.
// over_memory_estimate só é consumido por definitions/composition/rules/limits
// (engine); fora do header público (superfície de usuário = limits.hpp).
#pragma once

#include <cstddef>

#include "symmath/core/expression.hpp"

namespace symmath {

// true quando a estimativa de pegada (× fator de segurança) excede o orçamento.
bool over_memory_estimate(const Expression& form, std::size_t memory_budget_bytes);

}  // namespace symmath
