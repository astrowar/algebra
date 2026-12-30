// Forward declarations da camada publica — header MINIMO (so o namespace).
//
// Permite que um header declare funcoes com `const Expression&` / `Expression*`
// (ou `const Assumptions&`) sem incluir expression.hpp (Node completo) nem
// assumptions.hpp. Regra: so trocar expression.hpp por fwd.hpp quando o header
// NAO tem membro por valor, default `Expression()`/`Assumptions{}` ou corpo
// inline que chama metodos — esses continuam precisando do header completo.
// `IntrusivePtr` e declarado aqui para que intrusive_ptr.hpp (que define
// NodePtr = IntrusivePtr<const Node>) nao dependa de expression.hpp.
#pragma once

namespace symmath {

class Expression;
struct Node;
class Identifier;
class Assumptions;
struct Assumption;

template <class T>
class IntrusivePtr;

}  // namespace symmath
