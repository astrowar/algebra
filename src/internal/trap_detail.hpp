// trap_detail.hpp — declarações internas do canal de recusa por overflow.
// reject_overflow só é consumido por series/node_build/integer/patterns e
// definido em trap.cpp; fora do header público (superfície = trap.hpp).
#pragma once

namespace symmath {

// Reporta magnitude fora do intervalo e encerra sem retornar. Tipo distinto
// de reject para distinguir overflow de parâmetro malformado.
[[noreturn]] void reject_overflow(const char* context);

}  // namespace symmath
