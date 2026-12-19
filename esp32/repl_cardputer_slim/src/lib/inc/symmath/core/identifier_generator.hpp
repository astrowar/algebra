// Gerador deterministico de identificadores internos — decisao D2 do feedback.
//
// identidade de simbolo nao se confunde com identidade de variavel ligada: beta-reducao
// exige renomeacao alfa para evitar captura (lambda(x, lambda(y, x+y)) aplicado a y).
// Este gerador produz tokens atomicos sem estado global nem contador mutavel: cada
// operacao devolve um NOVO valor, preservando o contrato funcional (C1).
//
// O sufixo visivel ("x#3") existe apenas como conveniencia de impressao; a identidade
// continua sendo o Identifier completo.
#pragma once
#include "symmath/core/api.hpp"

#include <string_view>

#include "symmath/core/identifier.hpp"

namespace symmath {

class IdentifierGenerator {
 public:
  SYMMATH_API IdentifierGenerator() = default;
  SYMMATH_API explicit IdentifierGenerator(Identifier base, unsigned long long counter = 0);

  SYMMATH_API const Identifier& base() const { return base_; }
  SYMMATH_API unsigned long long counter() const { return counter_; }

  // Token derivado sem consumir o gerador: mesmo estado => mesmo resultado.
  SYMMATH_API Identifier generate() const;

  // Devolve o sucessor imutavel (counter + 1); este objeto permanece intacto.
  SYMMATH_API IdentifierGenerator advance() const;

 private:
  Identifier base_;
  unsigned long long counter_ = 0;
};

}  // namespace symmath
