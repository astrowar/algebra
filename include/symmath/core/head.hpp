// Cabeçalhos extensíveis — identidade tipada da "cabeça" de uma expressão.
//
// NodeIdentity classifica a especie de no do nucleo (enumeracao fechada); Head responde
// "sob qual identidade esta expressao", incluindo definicoes do usuario. Sem isso o
// Rule Engine precisaria tratar cabecalhos internos e funcoes definidas pelo usuario
// em categorias incompativeis.
#pragma once
#include "symmath/core/api.hpp"

#include <string_view>

#include "symmath/core/expression.hpp"
#include "symmath/core/identifier.hpp"

namespace symmath {

enum class HeadKind { Structural, Symbolic, Functional };

class Head {
 public:
  /**
   * @details Cria um cabeçalho estrutural padrão.
   */
  SYMMATH_API Head() = default;

  /**
   * @details Cria um cabeçalho estrutural a partir de um tipo de nó.
   * @param type Tipo estrutural do nó.
   */
  SYMMATH_API static Head structural(NodeIdentity type);
  /**
   * @details Cria um cabeçalho simbólico associado a um símbolo.
   * @param symbol Símbolo do cabeçalho.
   */
  SYMMATH_API static Head symbolic(Identifier symbol);
  /**
   * @details Cria um cabeçalho funcional a partir de um termo arbitrário.
   * @param term Termo usado como cabeçalho.
   */
  SYMMATH_API static Head functional(const Expression& term);

  /**
   * @details Retorna a espécie do cabeçalho.
   * @return Structural, Symbolic ou Functional.
   */
  SYMMATH_API HeadKind kind() const { return kind_; }
  /**
   * @details Retorna o tipo estrutural, ou Rational quando não estrutural.
   * @return Tipo estrutural do cabeçalho.
   */
  SYMMATH_API NodeIdentity structural_type() const;      // identity_of(NumericNodeType::Rational) quando nao for estrutural
  /**
   * @details Retorna o nome simbólico, ou Identifier() vazio quando não simbólico.
   * @return Símbolo do cabeçalho.
   */
  SYMMATH_API Identifier symbolic_name() const;      // Identifier() vazio quando nao for simbolico
  /**
   * @details Retorna o termo funcional, ou Expression() quando não funcional.
   * @return Termo do cabeçalho.
   */
  SYMMATH_API Expression functional_term() const;    // Expression() quando nao for funcional

  /**
   * @details Testa igualdade de espécie e conteúdo do cabeçalho.
   * @param other Cabeçalho comparado.
   * @return true quando espécie e conteúdo coincidem.
   */
  SYMMATH_API bool operator==(const Head& other) const;
  SYMMATH_API bool operator!=(const Head& other) const { return !(*this == other); }

 private:
  HeadKind kind_ = HeadKind::Structural;
  NodeIdentity structural_type_ = identity_of(NumericNodeType::Rational);
  Identifier symbol_;
  Expression term_;
};

/**
 * @details Retorna o cabeçalho extensível de qualquer expressão.
 * @param expression Expressão examinada.
 * @return Cabeçalho Structural, Symbolic ou Functional.
 * @note Expressão nula recusa via trap.
 */
SYMMATH_API Head head(const Expression& expression);

/**
 * @details Retorna o nome diagnóstico de um HeadKind.
 * @param kind Espécie consultada.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API std::string_view head_kind_name(HeadKind kind);

}  // namespace symmath
