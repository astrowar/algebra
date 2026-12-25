// integ_radical.hpp — PROVADOR DE RADICAIS do módulo calculus-integral-series (unidade privada).
//
// NÃO é API pública: vive sob src/calculus/ e pertence à linha calculus-integral-series do
// manifesto (precedente: integ_detail.*). Consumido por calc_detail::confirms_antiderivative.
//
// PROVA ALGÉBRICA DE IDENTIDADES COM UMA ÚNICA FAMÍLIA DE RAIZ:
//   Detecta as potências pow(b, p/q) com expoente racional não-inteiro da família de interesse
//   (base estrutural única; pode viver num só lado — ex. (√Q)² ≡ Q). Introduz um símbolo fresco S local da prova (_radical_S) e prova
//   left ≡ right no corpo de frações Q(atomos)[S]/(S^q − b), onde q = mmc dos denominadores.
//   Como S^q = b vale POR CONSTRUÇÃO (é a relação definidora da raiz), toda identidade provada
//   no quociente vale também para a raiz principal — soundness exata, sem aproximação.
//
// HONESTIDADE (nunca palpite): retorna false quando há mais de uma família de bases, famílias
// divergentes entre os lados, zero radicais, q > 6, expoentes fora do domínio racional/inteiro
// esperado, budget esgotado ou qualquer forma fora do alcance polynomializável da camada
// compartilhada internal/poly_canon.hpp.
#pragma once

#include "internal/poly_canon.hpp"   // CanonBudget (camada compartilhada; sem segunda verdade)
#include "symmath/core/expression.hpp"

namespace symmath {
namespace calc_integ {

/**
 * @details Prova left ≡ right assumindo EXATAMENTE a relação algébrica S^q = b para a única família de radicais pow(b, pᵢ/qᵢ) do par (famílias distintas/lados divergentes → false honesto; a família pode estar presente em apenas UM lado — a redução módulo S^q − b decide sound).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note `var` é a variável de integração do contexto chamador (documental: a prova é identiana em
 * todos os átomos, então nenhuma hipótese sobre `var` é necessária nem usada). Determinística e
 * pura (contrato C1): sem estado global, sem cache implícito; gasta `budget` e devolve false ao
 * esgotar. Caminho SYMMATH_NO_EXCEPTIONS: nada é lançado — formas inválidas viram false.
 */
bool radical_forms_equal(const Expression& left, const Expression& right,
                         const Expression& var, CanonBudget& budget);

}  // namespace calc_integ
}  // namespace symmath