// Equivalência matemática — contrato explícito, separado da igualdade estrutural.
//
// Distincao fundamental (feedback, item D3):
//   operator==      igualdade estrutural, barata e deterministica;
//   canonical(...)  forma normal interna (futuro Algebra Engine);
//   equivalent(a,b,h) equivalencia MATematica, que depende de dominio/hipoteses
//                    e pode custar recursos arbitrarios.
//
// `operator==` jamais deve executar simplificacao: isso tornaria a comparacao imprevisivel
// e quebraria o contrato funcional.
#pragma once

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

struct EquivalenceQuery {
  Assumptions assumptions;             // contexto sob o qual validar a equivalencia
  std::size_t max_nodes = 4096;        // orcamento local de trabalho
};

// Stub: devolve true somente para igualdade estrutural (somente o que se prova sem
// algebra). O motor real vai usar forma canonica + verificacao por diferenca.
bool equivalent(const Expression& left, const Expression& right);
bool equivalent(const Expression& left, const Expression& right,
                const Assumptions& assumptions);
bool equivalent(const Expression& left, const Expression& right,
                const EquivalenceQuery& query);

// Ordenação tipada. Complexos NÃO têm ordem total: devolver `Less`/`Greater` aqui seria
// mentira silenciosa, então o caso vira resultado explícito (mesma filosofia de D20/D21).
enum class OrderResult { Less, Equal, Greater, NotComparable };

const char* order_result_name(OrderResult result);   // diagnostico

OrderResult compare_values(const Expression& left, const Expression& right);

}  // namespace symmath
