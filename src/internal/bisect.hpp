// internal/bisect.hpp — primitivas de bisseção em Q: dona única do ponto médio e do passo.
// Antes: half_of local em solver/root_isolation, midpoint inline em solver/algebraic e o
// laço de numeric/roots::bisect — ver docs/audit_duplicidade_unificacao.md, §2 (solver).
// Escopo deliberado: SOMENTE o passo. O laço de numeric/roots::bisect (tolerância, orçamento,
// witness com avaliações/trace, zero exato) tem política própria e NÃO foi fundido.
// Escopo deliberado 2: bisect_step pressupõe avaliador total em Q (evaluate_at de algebraic);
// avaliadores opcionais (nullopt) ficam no chamador.
#pragma once

#include <utility>

#include "internal/poly_canon.hpp"  // canon_rat_add
#include "internal/rat_detail.hpp"  // rat_half (dona única do meio exato)
#include "symmath/core/rational_value.hpp"

namespace symmath::internal {

// Ponto médio exato de a e b em Q.
inline Rational midpoint(const Rational& a, const Rational& b) {
  return detail::rat_half(canon_rat_add(a, b));
}

// Um passo de bisseção: avalia no ponto médio; go_right(fmid) escolhe o lado que mantém
// a raiz (ex.: f<0 => raiz à direita em polinômio crescente através da raiz).
template <typename Eval, typename GoRight>
std::pair<Rational, Rational> bisect_step(const Rational& lo, const Rational& hi, Eval&& eval,
                                          GoRight&& go_right) {
  const Rational mid = midpoint(lo, hi);
  if (go_right(eval(mid))) return {mid, hi};
  return {lo, mid};
}

}  // namespace symmath::internal
