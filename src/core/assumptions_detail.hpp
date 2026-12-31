// assumptions_detail.hpp — ponte entre assumptions.cpp (dispatch prove/has_*)
// e assumptions_sos.cpp (fatia SOS). Só as duas entradas consumidas fora da
// fatia; a implementação (gram_sos_nonnegative_impl) fica anônima no TU SOS.
#pragma once

#include "symmath/core/expression.hpp"

namespace symmath {

enum class QuadCompletion { None, NonNegative, Positive };

QuadCompletion quad_completion(const Expression& expr);
bool is_sos_nonnegative(const Expression& expr);
bool gram_sos_nonnegative(const Expression& expr, bool require_positive_definite);

}  // namespace symmath
