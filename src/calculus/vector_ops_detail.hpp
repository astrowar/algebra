// vector_ops_detail.hpp — ponte entre vector_ops.cpp (núcleo) e
// vector_ops_theorems.cpp (slices L-COV: Lagrange/Gauss/Stokes/Newton).
// DiffComponentOutcome + diff_component: únicos símbolos do núcleo usados
// pelas fatias de teoremas. Sem isso, as fatias só chamam portas públicas.
#pragma once

#include "symmath/calculus/differentiate.hpp"  // DiffVar, ComponentBlockCause
#include "symmath/core/expression.hpp"
#include "symmath/core/failure_detail.hpp"    // FailureDetail
#include "symmath/core/failure_enums.hpp"     // FailureKind

namespace symmath {

// Desfecho de UMA derivada de componente: valor (nulo quando bloqueado) +
// canal de diagnóstico (kind, motivo opcional, causa tipada).
struct DiffComponentOutcome {
  Expression value;
  FailureKind kind = FailureKind::None;
  FailureDetail reason = FailureDetail::None;
  ComponentBlockCause cause = ComponentBlockCause::Unknown;
};

// D[e, vars] com motivo honesto (ver definição em vector_ops.cpp).
DiffComponentOutcome diff_component(const Expression& expression, const DiffVar& entry);

}  // namespace symmath
