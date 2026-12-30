// Forward declarations de Assumptions — header MINIMO.
//
// Para headers que so recebem `const Assumptions&` (nunca membro por valor,
// default `= {}`, vector<Assumption> ou corpo inline chamando metodos):
// incluir este header em vez de assumptions.hpp (460+ linhas + Expression
// completo). Headers que precisam da definicao completa continuam em
// assumptions.hpp; fwd.hpp declara as mesmas classes, sem definicao.
#pragma once

namespace symmath {

class Assumptions;
struct Assumption;

}  // namespace symmath
