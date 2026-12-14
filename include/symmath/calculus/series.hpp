// Series — ESQUELETO (superficie da pagina de referencia de Series).
//
// Fonte: https://reference.wolfram.com/language/ref/Series.html (conteudo real, obtido por
// curl). O que a pagina mostra e vira contrato aqui:
//
//   Series[f, {x, x0, n}]         ponto de expansao arbitrario;
//   Series[f, {n, Infinity, 5}]   expansao NO INFINITO — o ponto nao é um long long;
//   resultado carrega O[x]^n      truncamento visível na própria árvore;
//   Normal / ComposeSeries        operar sobre a serie sem descartar o residual.
//
// Semântica de `order` alinhada à Wolfram: O[x]^n retém os expoentes ESTRTITAMENTE menores
// que n, logo n é o primeiro expoente OMITIDO (limite exclusivo), não "maior grau guardado".
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/expression.hpp"

namespace symmath {

struct SeriesData {
  Expression expression;      // termos conhecidos + residual O(...)^order
  Expression variable;
  Expression expansion_point; // Expression() == 0; pode ser positive_infinity()
  long long order = 0;        // primeiro expoente omitido (limite exclusivo)

  SYMMATH_API bool at_infinity() const { return is_extended(expansion_point) &&
                                   extended_kind_of(expansion_point) == ExtendedKind::PosInfinity; }
};

// Series[f, {x, x0, n}]. `expansion_point` aceita qualquer Expression, incluindo
// positive_infinity(); use number(0) para Maclaurin.
SYMMATH_API SeriesData series(const Expression& expression, const Expression& variable, long long order,
                  const Expression& expansion_point = Expression());

// Conveniência: expansão em torno de zero.
SYMMATH_API SeriesData taylor(const Expression& expression, const Expression& variable, long long order);

// Normal: descarta o residual e devolve a expressão polinomial correspondente.
SYMMATH_API Expression normal_series(const SeriesData& data);

// ComposeSeries: usa uma série como função aplicada a outra.
SYMMATH_API Expression compose_series(const Expression& outer_series, const Expression& inner_series);

// Trunca uma expressão numa ordem dada, acrescentando o residual tipado.
SYMMATH_API Expression truncate_to_order(const Expression& expression, const Expression& variable,
                            long long order);

// Termo residual O(termo)^ordem, já como no Fn do núcleo (FnKind::BigO).
SYMMATH_API Expression big_o(const Expression& term, long long order);

SYMMATH_API bool has_residual_term(const Expression& expression);   // presença de O(...) na árvore

// [SER-CROSS-I] Integração termo-a-termo de série (FTC formal em Q): antiderivada formal que
// vanece no ponto de expansão — cada monômio c·u^k vira c/(k+1)·u^(k+1) sobre a base u do
// próprio residual O(u^n), e o resíduo sobe UMA ordem (integrar eleva todo expoente a 1).
// Família coberta: coeficientes RACIONAIS exatos, incluindo polos Laurent inteiros (k≤−2).
// Fora da família ⇒ AUSÊNCIA honesta (expressão nula): polo simples u⁻¹ (∫du/u=log),
// coeficiente não-racional (ex.: e em centro ≠ 0), corpo já expandido em torno de centro ≠ 0
// (formas estruturais reindexadas pelo fold — gap declarado) e expansão no infinito.
// Ordem no teto local (64) estoura ao somar +1 → reject_overflow nomeado.
SYMMATH_API SeriesData integrate_series(const SeriesData& data);

// [SER-COEFF] Acessor nomeado do coeficiente c_k (M7 de docs/reference/
// gap_series_limites_wolfram.md): delega para coefficient() da álgebra sobre normal_series(data)
// — normalizar ANTES é necessário porque um nó BigO contamina coefficient() direto (medido:
// c₀ lido da árvore crua devolve O(x^n)). Coeficiente zero omitido da árvore devolve AUSÊNCIA
// (nulo), mesma semântica de coefficient(); índice negativo é recusa nomeada. Em centro ≠ 0 o
// corpo é publicado já expandido na variável — leitura por potências da variável (pass-through).
SYMMATH_API Expression series_coefficient(const SeriesData& data, long long k);

}  // namespace symmath
