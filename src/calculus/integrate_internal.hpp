// integrate_internal.hpp — ponte entre as TUs de integracao (integrate.cpp,
// integrate_pv.cpp, integrate_faces.cpp). Apenas declaracoes de funcoes que
// cruzam fronteiras de TU; as definicoes vivem em symmath:: (nao anonimo),
// para que o link resolva sem duplicar logica. Sem efeito no binario.
#pragma once

#include "symmath/calculus/integrate.hpp"

namespace symmath {

// Ausencia calculada (Unevaluated) com falha estruturada e causa tipada.
// Definida em integrate.cpp (fora do namespace anonimo).
IntegrationResult missing(FailureKind kind,
                          IntegrationRefusal cause = IntegrationRefusal::None);

// Gate de polos transcendentais / fatia PV de ordem impar (definida em
// integrate_pv.cpp). Unico consumidor externo: a face definida de integrate.cpp.
std::optional<IntegrationResult> transcendental_pole_gate(const Expression& expression,
                                                          const Expression& var,
                                                          const Rational& lower,
                                                          const Rational& upper,
                                                          bool principal_value_opt_in);

}  // namespace symmath
