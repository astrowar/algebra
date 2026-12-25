// Atributos de avaliacao — ESQUELETO (tipado, sem strings na semantica).
//
// traduz a parte de Evaluation of Expressions que depende de atributos: eles nao
// sao texto associado ao simbolo, mas um conjunto enumerado que altera como a
// arvore e reduzida. O conjunto pertence a um valor imutavel (SymbolAttributes),
// entao consulta e composicao continuam puras.
#pragma once
#include "symmath/core/api.hpp"

#include <initializer_list>
#include <vector>

namespace symmath {

enum class Attribute {
  HoldAll,        // argumentos nunca sao avaliados antes da aplicacao
  HoldFirst,      // primeiro argumento preservado
  HoldRest,       // demais argumentos preservados
  SequenceHold,   // nao achata sequencias dentro do argumento
  Protected,      // definicoes nao podem ser sobrescritas
  Orderless,      // operandos comutativos (ordem canonica na reducao futura)
  Flat,           // associatividade (fundamental para padroes tipo f[f[x]])
  OneIdentity,    // identidade neutra invisivel nos padroes
  NumericFunction,  // avalia somente quando todos os argumentos sao numericos
  Listable          // distribui sobre listas
};

/**
 * @details Retorna o nome canônico de um Attribute.
 * @param attribute Atributo consultado.
 * @return Nome do atributo; "?" para valor fora do enum.
 */
SYMMATH_API const char* attribute_name(Attribute attribute);

class SymbolAttributes {
 public:
  /**
   * @details Cria um conjunto de atributos vazio.
   */
  SYMMATH_API SymbolAttributes() = default;
  /**
   * @details Cria um conjunto a partir de uma lista de atributos.
   * @param attributes Atributos iniciais.
   */
  SYMMATH_API explicit SymbolAttributes(std::vector<Attribute> attributes);
  /**
   * @details Cria um conjunto a partir de uma lista de inicialização.
   * @param attributes Atributos iniciais.
   */
  SYMMATH_API SymbolAttributes(std::initializer_list<Attribute> attributes);

  /**
   * @details Testa se o atributo está no conjunto.
   * @param attribute Atributo consultado.
   * @return true quando presente.
   */
  SYMMATH_API bool has(Attribute attribute) const;

  /**
   * @details Retorna um novo conjunto com o atributo acrescentado.
   * @param attribute Atributo a acrescentar.
   * @note O conjunto original permanece intacto.
   */
  SYMMATH_API SymbolAttributes with(Attribute attribute) const;
  /**
   * @details Retorna um novo conjunto sem o atributo.
   * @param attribute Atributo a remover.
   * @note O conjunto original permanece intacto.
   */
  SYMMATH_API SymbolAttributes without(Attribute attribute) const;

  /**
   * @details Retorna os atributos do conjunto.
   * @return Vetor de atributos.
   */
  SYMMATH_API const std::vector<Attribute>& attributes() const { return attributes_; }
  /**
   * @details Testa se o conjunto está vazio.
   * @return true quando não há atributos.
   */
  SYMMATH_API bool empty() const { return attributes_.empty(); }
  /**
   * @details Retorna a quantidade de atributos.
   * @return Número de atributos.
   */
  SYMMATH_API std::size_t size() const { return attributes_.size(); }

 private:
  std::vector<Attribute> attributes_;
};

/**
 * @details Cria um SymbolAttributes a partir de uma lista de inicialização.
 * @param list Atributos iniciais.
 * @return Novo conjunto com os atributos da lista.
 */
SYMMATH_API SymbolAttributes attributes(std::initializer_list<Attribute> list);

}  // namespace symmath
