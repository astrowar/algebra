// Ordenacao por insercao estavel para vetores pequenos (experimento ROM-05 do plano de flash).
// Substitui std::sort/std::stable_sort nos sitios onde o ganho de codigo compartilhado da STL
// supera o custo de O(n^2) no pior caso. Exigencias: iteradores de acesso aleatorio e ordenacao
// estrita fraca; elementos iguais preservam a ordem original (estabilidade, como stable_sort).
// NAO usar em entradas potencialmente grandes: medir antes se o sitio pode receber volumes altios.
#pragma once

#include <functional>
#include <utility>

namespace symmath {
namespace internal {

template<class It, class Compare = std::less<>>
void small_sort(It first, It last, Compare less = {}) {
    if (first == last) return;
    for (It it = first + 1; it != last; ++it) {
        for (It pos = it; pos != first && less(*pos, *(pos - 1)); --pos) {
            using std::swap;
            swap(*pos, *(pos - 1));
        }
    }
}

}  // namespace internal
}  // namespace symmath