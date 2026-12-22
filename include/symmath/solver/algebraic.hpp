// algebraic.hpp — [F4] DOMÍNIO AlgebraicNumber: números algébricos EXATOS não-racionais como
// citizens-first da solver layer (especificação do dono §3.3; adaptação medida em
// docs/numeric_architecture_adaptation.md). ESCOPO v1 (honesto e provável): radicais puros
// x^n − q com q racional positivo — exatamente os exemplos da spec (√2, ∛5). O gerador é sempre
// REDUZIDO à forma mínima (4^(1/4) defla para √2), o que dá IGUALDADE ESTRUTURAL confiável:
// polinômio mínimo é ÚNICO por número algébrico, e a isolamento é DETERMINÍSTICA (mesma entrada
// ⇒ mesmo testemunho), logo dois witnesses iguais são o MESMO número — sem epsilon, sem palpite.
// Fora do escopo v1 (recusa NOMEADA, nunca palpite): formas compostas (raiz de soma), radicais
// com base negativa, expoentes não inteiros. Ordenação total entre algébricos distintos fica na
// fila seguinte (refinamento por bisseção já existe em numeric/roots.cpp — consumidor futuro).
#pragma once

#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/integer.hpp"
#include "symmath/core/rational_value.hpp"

#include <optional>
#include <vector>

namespace symmath {

enum class AlgebraicRefusal {
  Accepted,
  NaoRadicalPuro,     // forma composta/símbolo/racional simples — fora do escopo v1 documentado
  BaseNaoPositiva,    // x^n − q com q≤0 não tem a raiz positiva canônica deste domínio
  ExpoenteInvalido    // expoente não inteiro ou n<2
};

SYMMATH_API const char* algebraic_refusal_name(AlgebraicRefusal refusal);

/* Testemunho bem-formado: polinômio mínimo ASCENDENTE [−q,0,…,1] em coeficientes INTIROS com
 * conteúdo gcd=1 e líder positivo; isolamento [lower,upper] com troca de sinal PROVADA nos dois
 * extremos (bisseção determinística de profundidade fixa — mesma entrada, mesmo testemunho). */
struct AlgebraicFromExpression;   // adiantamento: amigo abaixo
struct AlgebraicCompareResult;    // adiantamento: amigo abaixo

class AlgebraicNumber {
 public:
  SYMMATH_API AlgebraicNumber() = default;

  SYMMATH_API const std::vector<Integer>& polynomial() const { return polynomial_; }
  SYMMATH_API const Rational& lower() const { return lower_; }
  SYMMATH_API const Rational& upper() const { return upper_; }
  // Volta à AST na forma radical canonical reduzida: pow(rational(p,d), 1/n).
  SYMMATH_API std::optional<Expression> to_expression() const;
  // Igualdade EXATA estrutural: mesmo polinômio mínimo E mesmo testemunho de isolamento.
  // Válida porque o mínimo é único por número algébrico (unicidade clássica) e a construção do
  // testemunho é determinística — nunca compara aproximações.
  SYMMATH_API bool equals(const AlgebraicNumber& other) const;

 private:
  // Amizade cirúrgica: apenas o fabricante escreve nos campos do testemunho bem-formado.
  friend AlgebraicFromExpression algebraic_from_expression(const Expression& expression);
  friend AlgebraicCompareResult algebraic_compare(const AlgebraicNumber& left,
                                                  const AlgebraicNumber& right);

  // Refinamento de UM passo por sinal de p(mid): membro privado porque mexe nos campos do próprio
  // testemunho; chamador legítimo é algebraic_compare (amigo acima). Determinístico.
  void refine_by_sign(const std::vector<Integer>& poly);

  std::vector<Integer> polynomial_;   // ascendente; vazio = ausente
  Rational lower_, upper_;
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

SYMMATH_API const char* algebraic_order_name(AlgebraicOrder order);   // diagnostico
SYMMATH_API AlgebraicCompareResult algebraic_compare(const AlgebraicNumber& left,
                                                     const AlgebraicNumber& right);

// Reconhece pow(q, 1/n) com q∈Q>0, n inteiro ≥2; DEFLA完美 potências (4^(1/4)→√2) para que
// geradores diferentes do MESMO número chegue ao MESMO testemunho. Qualquer outra forma é recusa
// nomeada — ausência ≠ palpite, mesma disciplina da facade.
SYMMATH_API AlgebraicFromExpression algebraic_from_expression(const Expression& expression);

SYMMATH_API bool algebraic_numbers_equal(const AlgebraicNumber& left, const AlgebraicNumber& right);

}  // namespace symmath