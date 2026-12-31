// Simbolos e sua identidade — ESQUELETO (API puramente funcional, sem strings na
// semantica). Um simbolo e um Identifier atomico: "xy" e x*y sao valores distintos.
#pragma once
#include "symmath/core/api.hpp"

#include <string_view>

#include "symmath/core/fwd.hpp"  // so declaracoes: const Expression&
#include "symmath/core/identifier.hpp"

namespace symmath {

/**
 * @details Testa se a expressão é um nó Symbol.
 * @param expression Expressão examinada.
 * @return true apenas para nós Symbol não nulos.
 */
SYMMATH_API bool is_symbol(const Expression& expression);
// is_constant / is_rational / is_operator removidos: zero chamadores (código morto,
// audit de cobertura gcov — o tipo do nó é consultado direto via Expression::type()).

/**
 * @details Retorna a identidade do símbolo.
 * @param expression Expressão examinada.
 * @return Identidade quando é Symbol; Identifier() vazio para qualquer outro tipo.
 */
SYMMATH_API Identifier symbol_of(const Expression& expression);

/**
 * @brief Handle público de um símbolo (camada acima de `Identifier`).
 *
 * @details Valor imutável sem alocação e sem estado global: carrega apenas o
 * `Identifier` atômico (buffer fixo). Existe para que os chamadores manipulem
 * símbolos por tipo forte em vez de `std::string`/`std::string_view` soltos:
 * a representação interna (hoje `Identifier`; futuro: id internado/hash-consed)
 * pode mudar sem que nenhum sítio de chamada precise mudar. Toda construção
 * passa pela validação de `Identifier` (comprimento e '#').
 */
class Symbol {
 public:
  SYMMATH_API Symbol();
  SYMMATH_API explicit Symbol(const Identifier& id);
  SYMMATH_API Symbol(std::string_view text, Identifier::Origin origin = Identifier::Origin::User);

  /** @details true quando o símbolo é vazio (sem nome). */
  bool empty() const { return id_.empty(); }
  /** @details Identidade atômica subjacente. */
  SYMMATH_API const Identifier& id() const;
  /** @details Visão do texto (sem cópia, sobre o buffer interno). */
  SYMMATH_API std::string_view text() const;
  /** @details Procedência do nome. */
  SYMMATH_API Identifier::Origin origin() const;
  /** @details true quando o nome foi gerado (não pelo usuário). */
  SYMMATH_API bool generated() const;

  friend bool operator==(const Symbol& a, const Symbol& b) { return a.id_ == b.id_; }
  friend bool operator!=(const Symbol& a, const Symbol& b) { return !(a == b); }
  friend bool operator<(const Symbol& a, const Symbol& b) { return a.id_ < b.id_; }

 private:
  Identifier id_;
};

/**
 * @details Cria um nó Symbol a partir de um handle `Symbol`.
 * @param sym Símbolo.
 */
SYMMATH_API Expression symbol(const Symbol& sym);
/**
 * @details Cria um nó Constant a partir de um handle `Symbol`.
 * @param sym Símbolo.
 */
SYMMATH_API Expression constant(const Symbol& sym);

}  // namespace symmath

namespace std {
template <>
struct hash<symmath::Symbol> {
  /**
   * @details Hash derivado do `Identifier` subjacente (texto + procedência).
   * @param sym Símbolo hasheado.
   */
  SYMMATH_API std::size_t operator()(const symmath::Symbol& sym) const noexcept;
};
}  // namespace std
