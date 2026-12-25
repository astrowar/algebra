// integ_closure.hpp — ANTIDERIVAÇÃO POR FECHAMENTO DE ÓRBITA sob derivação (UNIDADE 7e).
//
// Por que existe: produtos exponenciais×trigonométricos×polinomiais (família G&R 2.66x) têm
// primitiva que vive num ESPAÇO DE DIMENSÃO FINITA fechado sob D (derivar apenas permuta e
// combina os mesmos átomos). O método é puramente algébrico — nenhuma tabela de integrais:
//   1. Órbita: f_0 = f; f_{k+1} = D[f_k] normalizado; até um elemento se tornar combinação
//      racional dos anteriores (dependência linear detectada por sistema exato em Racionais);
//   2. Coeficientes indeterminados: P = Σ p_j·f_j com D(P) = f vira M·p = coord(f), onde as
//      colunas de M são as coordenadas de D[f_j] na base fechada — resolvido por Gauss EXATO;
//   3. O oráculo oficial confirma derivando (nenhuma confiança no próprio método).
// Ausência honesta: órbita que não fecha dentro do teto (kOrbitCap) ou sistema inconsistente
// devolvem nullopt — nunca palpite. Determinístico e puro (C1): sem estado global nem cache.
#pragma once

#include <optional>

#include "symmath/core/expression.hpp"

namespace symmath {
namespace calc_integ {

/**
 * @details Tenta construir a primitiva por fechamento da órbita de `integrand` sob diferenciação em relação a `var`.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Devolve a expressão primitiva (sem garantia própria — o oráculo valida) ou nullopt quando a órbita não fecha no orçamento.
 */
std::optional<Expression> closure_antiderivative(const Expression& integrand,
                                                 const Expression& var);

}  // namespace calc_integ
}  // namespace symmath