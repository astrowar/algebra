// Atributos de avaliacao — ESQUELETO (tipado, sem strings na semantica).
//
// traduz a parte de Evaluation of Expressions que depende de atributos: eles nao
// sao texto associado ao simbolo, mas um conjunto enumerado que altera como a
// arvore e reduzida. O conjunto pertence a um valor imutavel (SymbolAttributes),
// entao consulta e composicao continuam puras.
#pragma once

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

const char* attribute_name(Attribute attribute);  // diagnostico / relatorio

class SymbolAttributes {
 public:
  SymbolAttributes() = default;
  explicit SymbolAttributes(std::vector<Attribute> attributes)
      : attributes_(std::move(attributes)) {}
  SymbolAttributes(std::initializer_list<Attribute> attributes) : attributes_(attributes) {}

  bool has(Attribute attribute) const;

  // Composicao funcional: devolve um novo conjunto com o atributo acrescentado.
  SymbolAttributes with(Attribute attribute) const;
  SymbolAttributes without(Attribute attribute) const;

  const std::vector<Attribute>& attributes() const { return attributes_; }
  bool empty() const { return attributes_.empty(); }
  std::size_t size() const { return attributes_.size(); }

 private:
  std::vector<Attribute> attributes_;
};

SymbolAttributes attributes(std::initializer_list<Attribute> list);

}  // namespace symmath
