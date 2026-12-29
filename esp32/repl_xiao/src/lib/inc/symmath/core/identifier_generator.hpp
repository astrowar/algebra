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
  /**
   * @details Cria um gerador com base e contador vazios.
   */
  SYMMATH_API IdentifierGenerator() = default;
  /**
   * @details Cria um gerador a partir de uma base e um contador inicial.
   * @param base Identificador base dos tokens derivados.
   * @param counter Contador inicial.
   */
  SYMMATH_API explicit IdentifierGenerator(Identifier base, unsigned long long counter = 0);

  /**
   * @details Retorna a base do gerador.
   * @return Base imutável dos tokens derivados.
   */
  SYMMATH_API const Identifier& base() const { return base_; }
  /**
   * @details Retorna o contador atual.
   * @return Contador usado na próxima geração.
   */
  SYMMATH_API unsigned long long counter() const { return counter_; }

  /**
   * @details Gera o token derivado do estado atual sem consumir o gerador.
   * @return Identificador derivado da base e do contador.
   * @note Mesmo estado gera o mesmo resultado; contador que não cabe recusa via trap.
   */
  SYMMATH_API Identifier generate() const;

  /**
   * @details Retorna o sucessor imutável com o contador incrementado.
   * @return Novo gerador com counter + 1; o original permanece intacto.
   */
  SYMMATH_API IdentifierGenerator advance() const;

 private:
  Identifier base_;
  unsigned long long counter_ = 0;
};

}  // namespace symmath
