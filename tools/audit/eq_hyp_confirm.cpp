// eq_hyp_confirm.cpp — EQU-HYP-001 (pré-correção): confirma/refuta dinamicamente o espelho
// hiperbólico de collapse_hit forçando a ordem de átomos na soma achatada.
// Baseline estático (trig_identities.cpp@6bf671a): hyper_pair exige terms[i]=Cosh² e
// terms[j]=Sinh²; com first=−cosh², second=+sinh² o guarda deixa passar e cai em
// `return doubled` → alegaria −cosh²+sinh² = cosh(2t) (certo seria −1).
// flatten_add NÃO reordena (canon_flatten puro) → ordem vem da construção.
#include "symmath/symmath.hpp"
#include <cstdio>
using namespace symmath;

static Expression sq(const Expression& e) { return pow(e, static_cast<long long>(2)); }

int main() {
  Expression t = symbol("t");
  // Ordem controlada: [−cosh²t, +sinh²t] — Cosh PRIMEIRO (gatilho do hyper_pair previsto)
  Expression lhs_ordered = (-sq(cosh(t))) + sq(sinh(t));
  std::printf("HYP-1 | equiv(-cosh^2 t + sinh^2 t , cosh(2t)) = %s   [previsto se defeito: TRUE; certo: false (= -1)]\n",
              equivalent(lhs_ordered, cosh(number(2) * t)) ? "TRUE" : "false");
  std::printf("HYP-2 | equiv(-cosh^2 t + sinh^2 t , -1)       = %s   [claim LEGITIMO verdadeiro; GAP se false]\n",
              equivalent(lhs_ordered, number(-1)) ? "TRUE" : "false");
  // Ordem oposta [cosh²t, −sinh²t] (CONF-9): deve permanecer TRUE-legítimo por qualquer caminho
  Expression lhs_rev = sq(cosh(t)) + (-sq(sinh(t)));
  std::printf("HYP-3 | equiv(cosh^2 t - sinh^2 t , 1)         = %s   [legítimo: TRUE esperado]\n",
              equivalent(lhs_rev, number(1)) ? "TRUE" : "false");
  // Variante com termo extra reordenando a soma (ângulo distinto para não colidir pares)
  Expression big = ((-sq(cosh(t))) + sq(sinh(t))) + symbol("w");
  std::printf("HYP-4 | equiv(-cosh^2 t + sinh^2 t + w , cosh(2t)+w) = %s\n",
              equivalent(big, cosh(number(2) * t) + symbol("w")) ? "TRUE" : "false");
  // Controles circulares de ordem (validam o modelo: sin-primeiro dispara, cos-primeiro não)
  Expression x = symbol("x");
  std::printf("CTRL-1 | equiv(sin^2 x - cos^2 x , 1)  = %s  [defeito EQU-001 conhecido: TRUE]\n",
              equivalent((sq(sin(x))) + (-sq(cos(x))), number(1)) ? "TRUE" : "false");
  std::printf("CTRL-2 | equiv(cos^2 x - sin^2 x , 1)  = %s  [ordem não dispara: false]\n",
              equivalent((sq(cos(x))) + (-sq(sin(x))), number(1)) ? "TRUE" : "false");
  return 0;
}