// nonzero_canon.hpp — forma CANÔNICA do sujeito de uma condição `nonzero(...)` ([CANON-NONZERO]).
//
// REGRA (a mesma já codificada no calculus por 632e9c6, em integ_detail.cpp peel_power_base):
// os zeros/singularidades de b^e com e RACIONAL NÃO-NULO são exatamente os de b. Um canal de
// condições que publica `nonzero(b^e)` descreve a MESMA obrigação numa forma não-canônica;
// `nonzero(b)` é a forma da casa (medido antes: solve(sqrt(a)*x+1==0,x) publicava nonzero(a^(1/2))
// enquanto intg(ln(x^2),x) já publicava nonzero(x)).
//
// POR QUE VIVE AQUI E NÃO EM Assumptions: o tipo não canoniza por si (`with()` é append-only e
// `has_nonzero()` compara estruturalmente — include/symmath/core/assumptions.hpp). Normalizar na
// fábrica reescreveria também o que o CHAMADOR declarou (e os portões avaliativos comparam pela
// forma declarada, ex. integrate.cpp has_nonzero(base)), então a normalização vive no sítio que
// PUBLICA condição inferida. espelho do calculus mantido de propósito: integ_detail.cpp preserva
// seu peel_power_base local (arquivo idêntico à cópia embarcada em esp32/repl_cardputer_slim).
#pragma once

#include "internal/ast_args.hpp"

#include "symmath/algebra/simplify.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {
namespace detail {

// Teto de profundidade IDÊNTICO ao espelho do calculus: quatro camadas cobrem todas as formas
// medidas (1/√x chega como pow(pow(x,1/2),-1)); acima do teto devolve o que há — nunca chute.
constexpr int kPeelDepthLimit = 4;

// Expoente lido como Rational EXATO. Dois formatos coexistem na casa e ambos têm de ser lidos:
//   * fábrica da lib: rational(1,2) — já é um nó Rational, try_rational() acerta direto;
//   * parser do REPL: 'sqrt(a)' vira pow(a, mul(1,pow(2,-1))) — aritmética exacta NÃO dobrada,
//     cujo try_rational() é NULL (medido). Sem a dobra canônica a forma peelável escapava do
//     canal — era exatamente o que o REPL publicava antes deste fix.
inline std::optional<Rational> exact_rational_exponent(const Expression& exponent) {
  if (const auto direct = exponent.try_rational()) return direct;
  return full_simplify(exponent).try_rational();
}

// b^e (e racional ≠ 0) tem o mesmo locus de singularidade que b ⇒ o sujeito canônico é b.
// Add(0, x) → x (somar zero não muda o locus — medido: condição saía nonzero(0 + √2)
// em vez de nonzero(2)). Demais formas voltam INTACTAS: nada aqui reescreve o que não é
// potência nem zero-soma.
inline Expression peel_nonzero_subject(const Expression& subject) {
  Expression current = subject;
  for (int depth = 0; depth < kPeelDepthLimit; ++depth) {
    if (current.type() == NodeType::Add && ast_arg_count(current) == 2u) {
      if (const auto zero = ast_arg_at(current, 0).try_rational(); zero && zero->is_zero()) {
        current = ast_arg_at(current, 1);
        continue;
      }
      if (const auto zero = ast_arg_at(current, 1).try_rational(); zero && zero->is_zero()) {
        current = ast_arg_at(current, 0);
        continue;
      }
      break;
    }
    if (current.type() == NodeType::Pow && ast_arg_count(current) == 2u) {
      const auto exponent = exact_rational_exponent(ast_arg_at(current, 1));
      if (!exponent || exponent->is_zero()) break;   // expoente 0/indecidível: para (DEC-09=A)
      current = ast_arg_at(current, 0);
      continue;
    }
    break;
  }
  return current;
}

// PONTO ÚNICO de publicação das condições `nonzero` INFERIDAS pelo solver e pelas famílias de EDO:
// mesma regra, um único lugar — chamadores não montam mais `nonzero(...)` diretamente.
inline Assumption nonzero_canonical(const Expression& subject) {
  return nonzero(peel_nonzero_subject(subject));
}

// Fábrica crua de item Nonzero (sem canonicalização do sujeito): o chamador já decidiu
// que o sujeito é a forma da casa. Antes vivia como cópia idêntica em algebra/
// {simplify,structural}.cpp.
inline Assumption nonzero_item(const Expression& subject) {
  Assumption item;
  item.kind = PredicateKind::Nonzero;
  item.subject = subject;
  return item;
}

}  // namespace detail
}  // namespace symmath
