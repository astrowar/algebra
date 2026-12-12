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

SYMMATH_API const char* attribute_name(Attribute attribute);  // diagnostico / relatorio

class SymbolAttributes {
 public:
  SYMMATH_API SymbolAttributes() = default;
  SYMMATH_API explicit SymbolAttributes(std::vector<Attribute> attributes)
      : attributes_(std::move(attributes)) {}
  SYMMATH_API SymbolAttributes(std::initializer_list<Attribute> attributes) : attributes_(attributes) {}

  SYMMATH_API bool has(Attribute attribute) const;

  // Composicao funcional: devolve um novo conjunto com o atributo acrescentado.
  SYMMATH_API SymbolAttributes with(Attribute attribute) const;
  SYMMATH_API SymbolAttributes without(Attribute attribute) const;

  SYMMATH_API const std::vector<Attribute>& attributes() const { return attributes_; }
  SYMMATH_API bool empty() const { return attributes_.empty(); }
  SYMMATH_API std::size_t size() const { return attributes_.size(); }

 private:
  std::vector<Attribute> attributes_;
};

SYMMATH_API SymbolAttributes attributes(std::initializer_list<Attribute> list);

}  // namespace symmath
