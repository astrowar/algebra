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

/**
 * @details Testa equivalência matemática entre duas expressões.
 * @param left Primeira expressão.
 * @param right Segunda expressão.
 * @return true apenas quando há prova de equivalência; ausência de prova devolve false.
 * @note Não é igualdade estrutural; Numeric não é provado por design.
 */
SYMMATH_API bool equivalent(const Expression& left, const Expression& right);
/**
 * @details Testa equivalência matemática sob hipóteses declaradas.
 * @param left Primeira expressão.
 * @param right Segunda expressão.
 * @param assumptions Hipóteses que habilitam regras condicionadas.
 * @return true apenas quando há prova sob as hipóteses.
 */
SYMMATH_API bool equivalent(const Expression& left, const Expression& right,
                const Assumptions& assumptions);
/**
 * @details Testa equivalência matemática com orçamento explícito de trabalho.
 * @param left Primeira expressão.
 * @param right Segunda expressão.
 * @param query Hipóteses e limite max_nodes.
 * @return true apenas quando há prova dentro do orçamento; fora dele devolve false.
 */
SYMMATH_API bool equivalent(const Expression& left, const Expression& right,
                const EquivalenceQuery& query);

// Ordenação tipada. Complexos NÃO têm ordem total: devolver `Less`/`Greater` aqui seria
// mentira silenciosa, então o caso vira resultado explícito (mesma filosofia de D20/D21).
enum class OrderResult { Less, Equal, Greater, NotComparable };

/**
 * @details Retorna o nome diagnóstico de um OrderResult.
 * @param result Resultado consultado.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* order_result_name(OrderResult result);

/**
 * @details Ordena matematicamente dois valores quando a ordem é provável.
 * @param left Primeiro valor.
 * @param right Segundo valor.
 * @return Menor, igual ou maior quando provável; NotComparable quando não há prova, incluindo complexos.
 */
SYMMATH_API OrderResult compare_values(const Expression& left, const Expression& right);

/**
 * @details Compara duas árvores por ordem estrutural total determinística.
 * @param left Primeira árvore.
 * @param right Segunda árvore.
 * @return -1, 0 ou +1 sempre; a expressão nula ordena antes de tudo.
 * @note Não é ordem matemática; 0 indica mesma árvore discriminante, não apenas mesmo tipo.
 */
SYMMATH_API int structural_order(const Expression& left, const Expression& right);

/**
 * @details Testa se left precede right na ordem estrutural total.
 * @param left Primeira árvore.
 * @param right Segunda árvore.
 * @return true quando structural_order(left, right) é negativo.
 */
SYMMATH_API bool structural_less(const Expression& left, const Expression& right);

/**
 * @details Hash estrutural determinístico de uma expressão (docs/nodes_passo2.md §7.2).
 * @param expression Expressão hasheada; expressão nula tem hash próprio estável.
 * @return Hash consistente com expr_equal: expr_equal(a, b) implica
 *         expression_hash(a) == expression_hash(b). Inclui os payloads que
 *         expr_equal discrimina (valor racional, bits do double, espécie,
 *         identidade de Fn, RelationKind, booleano) e os filhos em ordem.
 */
SYMMATH_API std::size_t expression_hash(const Expression& expression);

/**
 * @details Equivalência alfa: igual a expr_equal, mas parâmetros de Lambda e
 *          ligantes de Sum/Product/Integral/Series podem ser renomeados
 *          consistentemente (docs/nodes_passo2.md §10). Separa equivalência
 *          alfa de igualdade estrutural: lambda(x).x e lambda(y).y são
 *          alfa-equivalentes, mas não expr_equal.
 * @param left Primeira expressão.
 * @param right Segunda expressão.
 * @return true quando renomeação alfa de variáveis ligadas as iguala.
 */
SYMMATH_API bool alpha_equivalent(const Expression& left, const Expression& right);

}  // namespace symmath
