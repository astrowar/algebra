// ESQUELETO: classificacao de nos por tipo — funcoes puras, sem estado nem texto.
#include "symmath/core/symbol.hpp"
#include "symmath/core/expression.hpp"  // Expression completo + tipos de no (o header publico usa fwd.hpp)

namespace symmath {

bool is_symbol(const Expression& expression) {
  return !expression.is_null() && expression.type() == identity_of(AtomicNodeType::Symbol);
}

Identifier symbol_of(const Expression& expression) {
  return is_symbol(expression) ? expression.symbol_identity() : Identifier();
}

Symbol::Symbol() = default;
Symbol::Symbol(const Identifier& id) : id_(id) {}
Symbol::Symbol(std::string_view text, Identifier::Origin origin) : id_(text, origin) {}

const Identifier& Symbol::id() const { return id_; }
std::string_view Symbol::text() const { return id_.text(); }
Identifier::Origin Symbol::origin() const { return id_.origin(); }
bool Symbol::generated() const { return id_.generated(); }

Expression symbol(const Symbol& sym) { return symbol(sym.id()); }
Expression constant(const Symbol& sym) { return constant(sym.text()); }

}  // namespace symmath

namespace std {
std::size_t hash<symmath::Symbol>::operator()(const symmath::Symbol& sym) const noexcept {
  return std::hash<symmath::Identifier>{}(sym.id());
}
}  // namespace std
