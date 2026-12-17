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
//
// [NUMERIC-TYPES] Tipos numéricos ACEITOS e porquê:
//   Rational/Integer : aceitos; leis algébricas decididas em aritmética exata (prova real).
//   Constant (pi,e,i): aceitos onde há lei canônica da casa (cancelamentos, sinais).
//   Numeric (ilha D29): NÃO provável por design — payload double é OPACO: ~√2·~√2 = 2 não tem
//     prova simbólica aqui, então equivalent recusa (ausência ≠ palpite; nunca falso-positivo).
//     Avaliação numérica de payloads vive em n_evaluate (structural.hpp), rotulada ~.
// Motivo geral: equivalent só responde VERDADE sob prova; prova exigeexatidão, e Q é o domínio
// exato da casa. Recusa nomeada aqui é disciplina, não limitação (pin: numeric_injection).
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

struct EquivalenceQuery {
  Assumptions assumptions;             // contexto sob o qual validar a equivalencia
  std::size_t max_nodes = 4096;        // orcamento local de trabalho
};

/// EQUIVALÊNCIA MATEMÁTICA (não igualdade estrutural): provável-true quando a diferença
/// canoniciza a zero (motor polinomial real sobre internal/poly_canon) ou quando uma identidade
/// transcendental do catálogo cobre as duas formas; false quando NÃO SE PROVA — ausência de
/// prova nunca vira palpite. Determinismo: mesmo par => mesma resposta (contrato C1).
/// Ex.: `equivalent((x + 1) * (x - 1), x^2 - 1)` é true; `equivalent(x, y)` é false.
SYMMATH_API bool equivalent(const Expression& left, const Expression& right);
/// Variante sob hipóteses: habilitam regras seguras condicionadas dentro do normalizador
/// (ex.: `(b^m)^q -> b^(m*q)` só com positive(b)); sem elas a mesma pergunta pode ser false.
SYMMATH_API bool equivalent(const Expression& left, const Expression& right,
                const Assumptions& assumptions);
/// Variante com orçamento explícito (`max_nodes`): fora do orçamento devolve false
/// ("não provei", não "são diferentes" — o canal booleano não carrega motivo;
/// para equivalência COM domínio publicado use rational_equivalent, algebra/rational.hpp).
SYMMATH_API bool equivalent(const Expression& left, const Expression& right,
                const EquivalenceQuery& query);

// Ordenação tipada. Complexos NÃO têm ordem total: devolver `Less`/`Greater` aqui seria
// mentira silenciosa, então o caso vira resultado explícito (mesma filosofia de D20/D21).
enum class OrderResult { Less, Equal, Greater, NotComparable };

SYMMATH_API const char* order_result_name(OrderResult result);   // diagnostico

/// Ordenação MATEMÁTICA entre dois valores. Honestidade por tipo: só o que se prova
/// ordena — complexos e expressões genéricas sem prova de positividade saem como
/// `NotComparable` (ausência tipada, nunca um palpite de ordenação).
/// Ex.: `compare_values(number(1), number(2)) == OrderResult::Less`;
///      complexos comparados devolvem `OrderResult::NotComparable`.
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
// RELAÇÃO COM operator==: expr_equal TAMBÉM lê os campos discriminantes (numeric_payload é
// comparado bit a bit, extended_kind e fn_identity entram), então "mesma árvore?" responde junto
// com structural_order==0. Esta função continua sendo a ORDEM TOTAL (desempate determinístico e
// ordenação de coleções); operator== só responde identidade.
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
