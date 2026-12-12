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
#include "symmath/core/api.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

struct EquivalenceQuery {
  Assumptions assumptions;             // contexto sob o qual validar a equivalencia
  std::size_t max_nodes = 4096;        // orcamento local de trabalho
};

// Stub: devolve true somente para igualdade estrutural (somente o que se prova sem
// algebra). O motor real vai usar forma canonica + verificacao por diferenca.
SYMMATH_API bool equivalent(const Expression& left, const Expression& right);
SYMMATH_API bool equivalent(const Expression& left, const Expression& right,
                const Assumptions& assumptions);
SYMMATH_API bool equivalent(const Expression& left, const Expression& right,
                const EquivalenceQuery& query);

// Ordenação tipada. Complexos NÃO têm ordem total: devolver `Less`/`Greater` aqui seria
// mentira silenciosa, então o caso vira resultado explícito (mesma filosofia de D20/D21).
enum class OrderResult { Less, Equal, Greater, NotComparable };

SYMMATH_API const char* order_result_name(OrderResult result);   // diagnostico

SYMMATH_API OrderResult compare_values(const Expression& left, const Expression& right);

// Ordem ESTRUTURAL TOTAL sobre árvores — não é ordem matemática.
//
// Para que serve: desempate determinístico. `candidate_forms` promete devolver as formas em custo
// crescente com empate resolvido de forma reproduzível; `compare_values` não serve para isso (é
// numérico e devolve NotComparable na maior parte dos casos), e `expr_equal` só responde sim/não.
// Sem uma relação total, "determinístico" fica sem base verificável.
//
// Contrato: devolve -1, 0 ou +1, sempre. NÃO existe caso "incomparável": qualquer par de árvores
// tem posição definida, porque a comparação percorre campos determinísticos (tipo, payload, filhos).
// Antissimétrica e transitiva por construção (ordem lexicográfica sobre campos ordenáveis).
//
// RELAÇÃO COM operator==: expr_equal ignora numeric_payload, extended_kind e fn_identity. Aqui esses
// campos ENTRAM na comparação, então duas expressões podem ser estruturalmente iguais segundo
// operator== e ainda assim distintas para structural_order (dois Numeric com payloads diferentes).
// Quem precisa de desempate estável usa esta função; quem quer "é a mesma árvore?" usa ==.
//
// Regras de payload, todas explícitas para não depender de coincidência de float:
//   * Rational      — comparação exata (aritmética de Integer, sem arredondamento);
//   * Numeric       — NaN ordena depois de qualquer valor finito, ±∞ nos extremos; dois NaN só são
//                     iguais se os bits coincidirem (portanto reflexivo, ao contrário de ==);
//   * Symbol/Const  — texto do Identifier, depois origem (usuário antes de gerado);
//   * Fn            — enumerador FnKind, depois fn_identity;
//   * tipos         — pela ordem de declaração de NodeType. Estável dentro de um build, mas NÃO é
//                     ABI: não prometer que 3 < 5 survive entre versões.
// Expressão nula ordena antes de tudo (ausência primeiro).
SYMMATH_API int structural_order(const Expression& left, const Expression& right);

// Variantes práticas: true quando left < right, e hash consistente com a ordem (para ordenar
// coleções sem chamar structural_order N² vezes).
SYMMATH_API bool structural_less(const Expression& left, const Expression& right);

}  // namespace symmath
