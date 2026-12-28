// algebraic.hpp — [F4] DOMÍNIO AlgebraicNumber: números algébricos EXATOS não-racionais como
// citizens-first da solver layer (especificação do dono §3.3; adaptação medida em
// docs/numeric_architecture_adaptation.md). ESCOPO v1 (honesto e provável): radicais puros
// x^n − q com q racional positivo — exatamente os exemplos da spec (√2, ∛5). O gerador é sempre
// REDUZIDO à forma mínima (4^(1/4) defla para √2), o que dá IGUALDADE ESTRUTURAL confiável:
// polinômio mínimo é ÚNICO por número algébrico, logo identidade é o polinômio sozinho;
// o isolamento (AlgebraicWitness) é só a PROVA de que a raiz está presa — testemunhos
// diferentes da mesma raiz são o mesmo número, sem epsilon, sem palpite.
// Fora do escopo v1 (recusa NOMEADA, nunca palpite): formas compostas (raiz de soma), radicais
// com base negativa, expoentes não inteiros. Ordenação total entre algébricos distintos fica na
// fila seguinte (refinamento por bisseção já existe em numeric/roots.cpp — consumidor futuro).
#pragma once

#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/integer.hpp"
#include "symmath/core/rational_value.hpp"

#include <cstddef>
#include <optional>
#include <vector>

namespace symmath {

enum class AlgebraicRefusal {
  Accepted,
  NaoRadicalPuro,     // forma composta/símbolo/racional simples — fora do escopo v1 documentado
  BaseNaoPositiva,    // x^n − q com q≤0 não tem a raiz positiva canônica deste domínio
  ExpoenteInvalido    // expoente não inteiro ou n<2
};

/**
 * @details Devolve o literal ASCII canônico de uma causa de recusa ao reconhecer um número algébrico.
 * @param refusal causa de recusa a nomear
 * @return literal ASCII da causa; "?" para valor fora da tabela.
 */
SYMMATH_API const char* algebraic_refusal_name(AlgebraicRefusal refusal);

/* Testemunho bem-formado: polinômio mínimo ASCENDENTE [−q,0,…,1] em coeficientes INTIROS com
 * conteúdo gcd=1 e líder positivo; isolamento [lower,upper] com troca de sinal PROVADA nos dois
 * extremos (bisseção determinística de profundidade fixa — mesma entrada, mesmo testemunho). */

/* T-13 — testemunha de isolamento SEPARADA da identidade matemática.
 * Um AlgebraicWitness é apenas o intervalo [lower, upper] que contém a raiz
 * (com `depth`: quantas bisseções o produziram). Dois testemunhos são o
 * MESMO intervalo quando os dois extremos coincidem — profundidade é
 * proveniência do refinamento, não parte da identidade do intervalo, logo
 * `depth` não entra na igualdade. Mas "mesmo intervalo" NÃO é "mesmo
 * número": vários intervalos distintos podem isolar a mesma raiz, e
 * AlgebraicNumber::equals NÃO compara testemunhos (ver abaixo). */
struct AlgebraicWitness {
  Rational lower;
  Rational upper;
  std::size_t depth = 0;  // bisseções aplicadas para produzir [lower, upper]

  SYMMATH_API bool equals(const AlgebraicWitness& other) const {
    return lower == other.lower && upper == other.upper;
  }
};

inline bool operator==(const AlgebraicWitness& a, const AlgebraicWitness& b) {
  return a.equals(b);
}
inline bool operator!=(const AlgebraicWitness& a, const AlgebraicWitness& b) {
  return !a.equals(b);
}

struct AlgebraicFromExpression;   // adiantamento: amigo abaixo
struct AlgebraicCompareResult;    // adiantamento: amigo abaixo

class AlgebraicNumber {
 public:
  /**
   * @details Cria um AlgebraicNumber padrão, sem polinômio mínimo nem testemunho de isolamento associado.
   */
  SYMMATH_API AlgebraicNumber() = default;

  /**
   * @details Acessa o polinômio mínimo do número algébrico, em coeficientes inteiros em ordem ascendente.
   * @return polinômio mínimo armazenado; vazio quando o número não tem testemunho associado.
   */
  SYMMATH_API const std::vector<Integer>& polynomial() const { return polynomial_; }
  /**
   * @details Acessa a cota inferior racional do intervalo de isolamento do número algébrico.
   * @return cota inferior do testemunho de isolamento.
   */
  SYMMATH_API const Rational& lower() const { return witness_.lower; }
  /**
   * @details Acessa a cota superior racional do intervalo de isolamento do número algébrico.
   * @return cota superior do testemunho de isolamento.
   */
  SYMMATH_API const Rational& upper() const { return witness_.upper; }
  /**
   * @details Acessa o testemunho de isolamento (intervalo + profundidade) como valor.
   * @return cópia do testemunho; refinar o original não altera cópias devolvidas.
   */
  SYMMATH_API AlgebraicWitness witness() const { return witness_; }
  /**
   * @details Volta o número algébrico à AST na forma radical reduzida, como potência de um racional com expoente unitário fracionário.
   * @return expressão radical reduzida, ou nullopt quando o número não tem forma radical publicável.
   */
  SYMMATH_API std::optional<Expression> to_expression() const;
  /**
   * @details Compara dois números algébricos por identidade matemática: somente o polinômio mínimo.
   * @param other número algébrico a comparar
   * @return true somente quando os polinômios mínimos coincidem.
   * @note O polinômio mínimo é único por número algébrico e, na forma x^n−q, tem raiz positiva única — qualquer testemunho bem-formado isola ESSA raiz, logo o intervalo é prova, não identidade: testemunhos diferentes da mesma raiz são o mesmo número. Nunca compara aproximações.
   */
  SYMMATH_API bool equals(const AlgebraicNumber& other) const;
  /**
   * @details Compara os TESTEMUNHOS de isolamento (intervalos), não os números.
   * @param other número algébrico cujo testemunho é comparado
   * @return true somente quando lower e upper coincidem exatamente (comportamento pré-T-13 de equals).
   */
  SYMMATH_API bool same_witness(const AlgebraicNumber& other) const;

 private:
  /**
   * @details Declaração de amizade do fabricante de AlgebraicNumber dentro da classe, permitindo-lhe escrever os campos do testemunho bem-formado.
   * @param expression expressão a reconhecer como radical puro
   */
  friend AlgebraicFromExpression algebraic_from_expression(const Expression& expression);
  /**
   * @details Declaração de amizade do comparador de AlgebraicNumber dentro da classe, permitindo-lhe acessar o testemunho para comparação e refinamento.
   * @param left primeiro número algébrico
   * @param right segundo número algébrico
   */
  friend AlgebraicCompareResult algebraic_compare(const AlgebraicNumber& left,
                                                  const AlgebraicNumber& right);

  /**
   * @details Refina o testemunho de isolamento em um passo, decidindo o lado da raiz pelo sinal do polinômio no ponto médio.
   * @param poly polinômio mínimo cujos sinais orientam o refinamento
   * @note Privado porque mexe nos campos do próprio testemunho; determinístico.
   */
  void refine_by_sign(const std::vector<Integer>& poly);

  std::vector<Integer> polynomial_;   // ascendente; vazio = ausente
  AlgebraicWitness witness_;          // prova de isolamento, NÃO identidade (T-13)
};

struct AlgebraicFromExpression {
  std::optional<AlgebraicNumber> value;
  AlgebraicRefusal refusal = AlgebraicRefusal::NaoRadicalPuro;
};

/* ORDENAÇÃO TOTAL entre algébricos distintos ([F4/follow-up]): intervalos disjuntos decidem na
 * hora (raízes presas em extremos ordenados); sobrepostos REFINAM por bisseção EXATA — p(mid) dá
 * o lado da raiz sem epsilon — sempre encolhendo o MAIS LARGO primeiro (garantia de separação para
 * raízes distintas). Orçamento esgotado é AUSÊNCIA nomeada, nunca palpite de ordem. */
enum class AlgebraicOrder { Less, Equal, Greater };

enum class AlgebraicComparisonStatus { Decided, BudgetExhausted };

struct AlgebraicCompareResult {
  AlgebraicComparisonStatus status = AlgebraicComparisonStatus::BudgetExhausted;
  std::optional<AlgebraicOrder> order;   // presente somente quando status == Decided
};

/**
 * @details Devolve o literal ASCII canônico de uma ordenação entre algébricos.
 * @param order ordenação a nomear
 * @return literal ASCII da ordenação; "?" para valor fora da tabela.
 */
SYMMATH_API const char* algebraic_order_name(AlgebraicOrder order);
/**
 * @details Compara dois números algébricos distintos devolvendo sua ordem total, refinando os intervalos de isolamento até separá-los ou até esgotar o orçamento.
 * @param left primeiro número algébrico
 * @param right segundo número algébrico
 * @return ordem decidida quando os intervalos se separam; orçamento esgotado é ausência nomeada, nunca palpite de ordem.
 */
SYMMATH_API AlgebraicCompareResult algebraic_compare(const AlgebraicNumber& left,
                                                     const AlgebraicNumber& right);

/**
 * @details Reconhece uma expressão como radical puro de base racional positiva e expoente inteiro maior ou igual a 2, deflacionando potências para a forma reduzida canônica.
 * @param expression expressão a reconhecer
 * @return número algébrico reduzido quando a forma é radical puro; recusa nomeada para qualquer outra forma.
 */
SYMMATH_API AlgebraicFromExpression algebraic_from_expression(const Expression& expression);

/**
 * @details Indica se dois números algébricos representam exatamente o mesmo número, por igualdade estrutural de polinômio mínimo (testemunho é prova, não identidade — T-13).
 * @param left primeiro número algébrico
 * @param right segundo número algébrico
 * @return true quando os polinômios mínimos coincidem.
 */
SYMMATH_API bool algebraic_numbers_equal(const AlgebraicNumber& left, const AlgebraicNumber& right);

}  // namespace symmath