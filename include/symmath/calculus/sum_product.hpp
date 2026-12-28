// Somatórias e produtórios simbólicos — Sum/Product preservam a estrutura.
//
// CONTRATO CENTRAL (ausência sobre palpite, como no resto da casa): uma somatória que o
// motor não prova em forma fechada NÃO vira aproximação nem erro — ela é PRESERVADA como
// nó `Calculus::Sum` (evaluate_sum devolve status UnevaluatedPreserved com `value` = o nó).
// Divergente provado nunca vira número: value nulo + status Divergent nomeado.
// Famílias fechadas (prova elementar, verificadas contra o Mathematica):
//   finitas: polinômios em k até grau 7 (Faulhaber, G&R 0.121), geométricas e
//   aritmético-geométricas, telescópicas racionais (detecção por apart + verificação por
//   forma racional canônica), fatorial k·k! , binomiais (ΣC(n,k), Σ(−1)^k C(n,k), Σk·C(n,k),
//   hockey-stick), constantes; infinitas: geométrica via series_sum (DEC-32, hipóteses
//   declaradas), p-séries com ζ(2m) m≤5, alternada 1/k → ln 2, 1/k! → e, telescópio com
//   resíduo → 0. Fora dessas famílias ⇒ preservação, nunca valor plausível.
// Nó: sum_node(termo, índice, inf, sup) = Calculus::Sum {termo, list{índice, inf, sup}};
// limites simbólicos são aceitos (sup = símbolo n, sup = ∞ via positive_infinity()).
#pragma once
#include "symmath/core/api.hpp"

#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/error.hpp"        // ErrorInfo (parâmetro err das faces de retorno nu)
#include "symmath/core/failure.hpp"
#include "symmath/core/integer.hpp"
#include "symmath/core/proof_origin.hpp"

namespace symmath {

struct SumRange {
  Expression index;
  Expression lower;
  Expression upper;
  // [C-F13] APPEND-ONLY: passo entre termos. Nulo (default) = 1, forma atual
  // byte-a-byte. Só inteiro literal >= 1 com limites inteiros é reindexado
  // em evaluate_sum_multi; demais formas são recusa nomeada (ausência honesta).
  Expression step;
};

/**
 * @details Construtores de nó (sem avaliação): o termo fica intacto até evaluate_sum/evaluate_product.
 * @return Result com o valor ou Error com falha estrutural.
 */
SYMMATH_API Result<Expression> sum_node(const Expression& term, const Expression& index,
                                const Expression& lower, const Expression& upper);
/**
 * @details Constrói o nó de produtório Π term(index) sem avaliar.
 * @param term termo em função do índice
 * @param index símbolo do produtório
 * @param lower limite inferior
 * @param upper limite superior
 * @return Result com o nó construído ou recusa nomeada de entrada inválida.
 */
SYMMATH_API Result<Expression> product_node(const Expression& term, const Expression& index,
                                    const Expression& lower, const Expression& upper);
/**
 * @details Coeficiente binomial C(n, k) como átomo tipado FnKind::Binomial (sem avaliação).
 * @return Result com o valor ou Error com falha estrutural.
 */
SYMMATH_API Result<Expression> binomial(const Expression& n, const Expression& k);
/**
 * @details Número harmônico H(x) = Σ_{k=1}^{x} 1/k (um argumento) e generalizado H(x, p) = Σ_{k=1}^{x} 1/k^p (dois argumentos), como átomos FnKind::HarmonicNumber (sem avaliação; p inteiro positivo).
 * @return Result com o valor ou Error com falha estrutural.
 */
SYMMATH_API Result<Expression> harmonic_number(const Expression& x);
/**
 * @details Constrói o átomo de número harmônico generalizado H(x, p) sem avaliar.
 * @param x número de termos do harmônico
 * @param p expoente dos termos; inteiro positivo
 * @return Result com o átomo HarmonicNumber ou recusa nomeada de entrada inválida.
 */
SYMMATH_API Result<Expression> harmonic_number(const Expression& x, const Expression& p);
/**
 * @details Função zeta de Riemann Zeta(p) = Σ_{k=1}^{∞} 1/k^p (p > 1), como átomo FnKind::Zeta (sem avaliação; as pares fecham em π na lib via zeta_even).
 * @return Result com o valor ou Error com falha estrutural.
 */
SYMMATH_API Result<Expression> zeta(const Expression& p);
/**
 * @details Derivada de ordem k (inteiro >= 0 literal) de ζ(s): representação canônica de d^k/ds^k ζ(s). k=0 dobra para zeta(s); k não-inteiro/negativo é recusa nomeada. Numérico: k=1, 2 especiais e k=3..8 via Euler–Maclaurin genérica / reflexão (num_detail).
 * @return Result com o valor ou Error com falha estrutural.
 */
SYMMATH_API Result<Expression> zeta_deriv(const Expression& k, const Expression& s);
/**
 * @details Função poligama PolyGamma(n, z); `digamma(z)` é o caso n == 0, ψ(z) — forma fechada de Σ c/(k+a) e de quadráticas irredutíveis (sem avaliação).
 * @return Result com o valor ou Error com falha estrutural.
 */
SYMMATH_API Result<Expression> polygamma(const Expression& n, const Expression& z);
/**
 * @details Constrói o átomo de função digamma ψ(z) sem avaliar.
 * @param z argumento da função
 * @return Result com o átomo PolyGamma de ordem zero ou recusa nomeada de entrada inválida.
 */
SYMMATH_API Result<Expression> digamma(const Expression& z);

// --- Polinômios especiais [C-F15] ----------------------------------------------
// Fábricas públicas de polinômios clássicos em `x`, para inteiro n >= 0,
// calculados pelas recorrências de três termos com coeficientes exatos em ℚ
// e devolvidos EXPANDIDOS (polinômio racional puro, sem Fn): a avaliação
// numérica passa pela substituição de `x` seguida de n_value/numv_eval.
// n < 0 (ou não-inteiro, na face Expression) é recusa nomeada
// InvalidArgument; n > 64 é ResourceLimit (teto local, mesmo do Hermite
// de ode_exact). P_n: P_0=1, P_1=x, (n+1)P_{n+1}=(2n+1)x P_n - n P_{n-1}.
// T_n/U_n (Chebyshev): T_0=1, T_1=x; U_0=1, U_1=2x; Q_{n+1}=2x Q_n - Q_{n-1}.
// L_n (Laguerre, 1ª espécie): L_0=1, L_1=1-x,
// (n+1)L_{n+1}=(2n+1-x)L_n - n L_{n-1}.
// L_n^(alpha) (Laguerre generalizado): L_0^(alpha)=1, L_1^(alpha)=1+alpha-x,
// (n+1)L_{n+1}^(alpha)=(2n+1+alpha-x)L_n^(alpha) - (n+alpha)L_{n-1}^(alpha),
// para alpha racional >= 0; alpha = 0 dobra exatamente para laguerre_l.
// H_n (Hermite físico): H_0=1, H_1=2x, H_{n+1}=2x H_n - 2n H_{n-1}.
/**
 * @details Polinômio de Legendre P_n(x) expandido, para n >= 0.
 * @return Result com o polinômio; n negativo é InvalidArgument nomeado.
 */
SYMMATH_API Result<Expression> legendre_p(long long n, const Expression& x);
/**
 * @details Polinômio de Legendre P_n(x) com n inteiro literal em Expression.
 * @return Result com o polinômio; n não-inteiro/negativo é InvalidArgument.
 */
SYMMATH_API Result<Expression> legendre_p(const Expression& n, const Expression& x);
/**
 * @details Polinômio de Chebyshev de 1ª espécie T_n(x) expandido, para n >= 0.
 * @return Result com o polinômio; n negativo é InvalidArgument nomeado.
 */
SYMMATH_API Result<Expression> chebyshev_t(long long n, const Expression& x);
/**
 * @details Polinômio de Chebyshev de 1ª espécie T_n(x) com n inteiro literal.
 * @return Result com o polinômio; n não-inteiro/negativo é InvalidArgument.
 */
SYMMATH_API Result<Expression> chebyshev_t(const Expression& n, const Expression& x);
/**
 * @details Polinômio de Chebyshev de 2ª espécie U_n(x) expandido, para n >= 0.
 * @return Result com o polinômio; n negativo é InvalidArgument nomeado.
 */
SYMMATH_API Result<Expression> chebyshev_u(long long n, const Expression& x);
/**
 * @details Polinômio de Chebyshev de 2ª espécie U_n(x) com n inteiro literal.
 * @return Result com o polinômio; n não-inteiro/negativo é InvalidArgument.
 */
SYMMATH_API Result<Expression> chebyshev_u(const Expression& n, const Expression& x);
/**
 * @details Polinômio de Laguerre L_n(x) de 1ª espécie expandido, para n >= 0.
 * @return Result com o polinômio; n negativo é InvalidArgument nomeado.
 */
SYMMATH_API Result<Expression> laguerre_l(long long n, const Expression& x);
/**
 * @details Polinômio de Laguerre L_n(x) com n inteiro literal em Expression.
 * @return Result com o polinômio; n não-inteiro/negativo é InvalidArgument.
 */
SYMMATH_API Result<Expression> laguerre_l(const Expression& n, const Expression& x);
/**
 * @details Polinômio de Laguerre generalizado L_n^(alpha)(x) expandido, para n >= 0
 * e alpha racional >= 0 (face Rational exata).
 * @return Result com o polinômio; n negativo ou alpha negativo é InvalidArgument;
 * alpha = 0 dobra exatamente para laguerre_l(n, x); n > 64 é ResourceLimit.
 */
SYMMATH_API Result<Expression> laguerre_l_alpha(long long n, const Rational& alpha,
                                                const Expression& x);
/**
 * @details Polinômio de Laguerre generalizado L_n^(alpha)(x) com alpha literal em
 * Expression (deve ser racional >= 0).
 * @return Result com o polinômio; alpha não-racional/negativo é InvalidArgument.
 */
SYMMATH_API Result<Expression> laguerre_l_alpha(long long n, const Expression& alpha,
                                                const Expression& x);
/**
 * @details Polinômio de Laguerre generalizado L_n^(alpha)(x) com n e alpha inteiros/
 * racionais literais em Expression.
 * @return Result com o polinômio; n não-inteiro/negativo ou alpha não-racional/
 * negativo é InvalidArgument.
 */
SYMMATH_API Result<Expression> laguerre_l_alpha(const Expression& n, const Expression& alpha,
                                                const Expression& x);
/**
 * @details Polinômio de Hermite físico H_n(x) expandido, para n >= 0.
 * @return Result com o polinômio; n negativo é InvalidArgument nomeado.
 */
SYMMATH_API Result<Expression> hermite_h(long long n, const Expression& x);
/**
 * @details Polinômio de Hermite físico H_n(x) com n inteiro literal.
 * @return Result com o polinômio; n não-inteiro/negativo é InvalidArgument.
 */
SYMMATH_API Result<Expression> hermite_h(const Expression& n, const Expression& x);

// --- Hipergeométrica de Gauss [C-F20 hyperexpand] ------------------------------
// `hyperexpand` expande `hypergeometric_2f1(a, b; c; z)` na soma de sua
// série de Pochhammer `Σ (a)_k (b)_k / (c)_k · z^k / k!`. FATIA CONTIDA:
// a série TERMINANTE é expandida — quando a ou b é inteiro <= 0 (o grau
// é min(n_a, n_b)), a soma é finita e EXATA (recorrência em ℚ dos
// coeficientes, teto de grau 64). Quando só a forma de Kummer termina —
// 2F1(a,b;c;z) = (1-z)^(c-a-b) · 2F1(c-a, c-b; c; z) com c-a ou c-b
// inteiro <= 0 (grau transformado min dos graus não-positivos, teto 64) —
// publica-se (1-z)^(c-a-b) vezes o polinômio transformado; z racional
// fora de |z| < 1 recusa nesse caminho (fatia verificada pela série
// original). Sem terminação em nenhuma das duas formas, `c` polo
// (0, -1, -2, ...), parâmetros não-racionais ou entrada fora do nó são
// recusas nomeadas — nunca soma truncada apresentada como igualdade.
// A derivada de 2F1 (regra (a*b/c)·2F1(a+1,b+1;c+1;·)) fica fora: o nó
// não tem linha em fn_catalog, logo `differentiate` recusa (fail-closed);
// a verificação da expansão usa `differentiate` do polinômio expandido.
/**
 * @details Expande 2F1(a, b; c; z) quando a série termina (a ou b inteiro <= 0),
 * ou quando só a forma de Kummer termina (c-a ou c-b inteiro <= 0), via
 * (1-z)^(c-a-b) · 2F1(c-a, c-b; c; z).
 * @param expression Nó `hypergeometric_2f1(a, b; c; z)` a expandir.
 * @return Result com a forma exata (polinômio, ou (1-z)^(c-a-b) vezes o
 * polinômio transformado no caminho de Kummer), ou Error nomeado fora da fatia.
 */
SYMMATH_API Result<Expression> hyperexpand(const Expression& expression);

// --- Hipergeométrica generalizada 3F2 [C-F20 hyperexpand, fatia terminante] ---
// Não há nó `FnKind::Hypergeometric3F2` no catálogo (append-only: o enum
// FnKind não ganha membro novo nesta fatia), logo `hyperexpand_3f2` é uma
// entrada por PARÂMETROS: recebe (a1, a2, a3; b1, b2; z) como Expressions e
// publica diretamente o polinômio terminante de
// `Σ (a1)_k (a2)_k (a3)_k / ((b1)_k (b2)_k · k!) · z^k`.
// Critério de terminação: algum de a1, a2, a3 é inteiro <= 0; o grau é o
// MÍNIMO de (-a_i) sobre esses parâmetros (o primeiro fator nulo da
// recorrência), com teto de grau 64 (kSpecialPolyNMax, mesmo do 2F1).
// A recorrência é exata em ℚ: coeff_{k} = coeff_{k-1} ·
// (a1+k-1)(a2+k-1)(a3+k-1) / ((b1+k-1)(b2+k-1)·k). A forma publicada é a
// mesma do caminho terminante de `hyperexpand`: soma de `coeff_k · z^k`
// (z racional vira valor exato em ℚ; z simbólico, `expand()` da soma).
// Recusas reusam os canais nomeados do 2F1: não-terminante ⇒
// `hyperexpand_series_not_terminating` (NotSupported), grau > 64 ⇒
// `hyperexpand_degree_over_budget` (ResourceLimit), parâmetro não-racional
// ⇒ `hyperexpand_parameters_not_rational`, b1/b2 polo (inteiro <= 0) ⇒
// `hyperexpand_c_pole`, argumento nulo ⇒ `hyperexpand_invalid_expression`
// (InvalidArgument). Sem transformações (Kummer-analogas) nesta fatia:
// fora da terminação direta, recusa — nunca soma truncada como igualdade.
/**
 * @details Expande 3F2(a1, a2, a3; b1, b2; z) quando a série termina
 * (algum a_i inteiro <= 0, grau = min(-a_i) <= 64), via recorrência de
 * Pochhammer exata em ℚ.
 * @param a1 Primeiro parâmetro superior (racional).
 * @param a2 Segundo parâmetro superior (racional).
 * @param a3 Terceiro parâmetro superior (racional).
 * @param b1 Primeiro parâmetro inferior (racional, não polo).
 * @param b2 Segundo parâmetro inferior (racional, não polo).
 * @param z Argumento da série (racional ou símbolo).
 * @return Result com o polinômio exato, ou Error nomeado fora da fatia.
 */
SYMMATH_API Result<Expression> hyperexpand_3f2(const Expression& a1, const Expression& a2,
                                               const Expression& a3, const Expression& b1,
                                               const Expression& b2, const Expression& z);

// --- Hipergeométrica generalizada 4F3 [C-F20 hyperexpand, fatia terminante] ---
// Espelho de `hyperexpand_3f2`: não há nó FnKind para 4F3 (append-only: o
// enum FnKind não ganha membro novo nesta fatia), logo `hyperexpand_4f3` é
// uma entrada por PARÂMETROS: recebe (a1, a2, a3, a4; b1, b2, b3; z) como
// Expressions e publica diretamente o polinômio terminante de
// `Σ (a1)_k (a2)_k (a3)_k (a4)_k / ((b1)_k (b2)_k (b3)_k · k!) · z^k`.
// Critério de terminação: algum de a1, a2, a3, a4 é inteiro <= 0; o grau é
// o MÍNIMO de (-a_i) sobre esses parâmetros (o primeiro fator nulo da
// recorrência), com teto de grau 64 (kSpecialPolyNMax, mesmo do 2F1).
// A recorrência é exata em ℚ: coeff_{k} = coeff_{k-1} ·
// (a1+k-1)(a2+k-1)(a3+k-1)(a4+k-1) / ((b1+k-1)(b2+k-1)(b3+k-1)·k). A
// forma publicada é a mesma do caminho terminante de `hyperexpand`: soma
// de `coeff_k · z^k` (z racional vira valor exato em ℚ; z simbólico,
// `expand()` da soma). Recusas reusam os canais nomeados do 2F1/3F2:
// não-terminante ⇒ `hyperexpand_series_not_terminating` (NotSupported),
// grau > 64 ⇒ `hyperexpand_degree_over_budget` (ResourceLimit), parâmetro
// não-racional ⇒ `hyperexpand_parameters_not_rational`, b1/b2/b3 polo
// (inteiro <= 0) ⇒ `hyperexpand_c_pole`, argumento nulo ⇒
// `hyperexpand_invalid_expression` (InvalidArgument). Sem transformações
// nesta fatia: fora da terminação direta, recusa — nunca soma truncada
// como igualdade.
/**
 * @details Expande 4F3(a1, a2, a3, a4; b1, b2, b3; z) quando a série termina
 * (algum a_i inteiro <= 0, grau = min(-a_i) <= 64), via recorrência de
 * Pochhammer exata em ℚ.
 * @param a1 Primeiro parâmetro superior (racional).
 * @param a2 Segundo parâmetro superior (racional).
 * @param a3 Terceiro parâmetro superior (racional).
 * @param a4 Quarto parâmetro superior (racional).
 * @param b1 Primeiro parâmetro inferior (racional, não polo).
 * @param b2 Segundo parâmetro inferior (racional, não polo).
 * @param b3 Terceiro parâmetro inferior (racional, não polo).
 * @param z Argumento da série (racional ou símbolo).
 * @return Result com o polinômio exato, ou Error nomeado fora da fatia.
 */
SYMMATH_API Result<Expression> hyperexpand_4f3(const Expression& a1, const Expression& a2,
                                               const Expression& a3, const Expression& a4,
                                               const Expression& b1, const Expression& b2,
                                               const Expression& b3, const Expression& z);

// --- Hipergeométrica generalizada 5F4 [C-F20 hyperexpand, fatia terminante] ---
// Espelho de `hyperexpand_4f3`: não há nó FnKind para 5F4 (append-only: o
// enum FnKind não ganha membro novo nesta fatia), logo `hyperexpand_5f4` é
// uma entrada por PARÂMETROS: recebe (a1, a2, a3, a4, a5; b1, b2, b3, b4; z)
// como Expressions e publica diretamente o polinômio terminante de
// `Σ (a1)_k (a2)_k (a3)_k (a4)_k (a5)_k / ((b1)_k (b2)_k (b3)_k (b4)_k · k!) · z^k`.
// Critério de terminação: algum de a1, a2, a3, a4, a5 é inteiro <= 0; o grau é
// o MÍNIMO de (-a_i) sobre esses parâmetros (o primeiro fator nulo da
// recorrência), com teto de grau 64 (kSpecialPolyNMax, mesmo do 2F1).
// A recorrência é exata em ℚ: coeff_{k} = coeff_{k-1} ·
// (a1+k-1)(a2+k-1)(a3+k-1)(a4+k-1)(a5+k-1) / ((b1+k-1)(b2+k-1)(b3+k-1)(b4+k-1)·k). A
// forma publicada é a mesma do caminho terminante de `hyperexpand`: soma
// de `coeff_k · z^k` (z racional vira valor exato em ℚ; z simbólico,
// `expand()` da soma). Recusas reusam os canais nomeados do 2F1/3F2/4F3:
// não-terminante ⇒ `hyperexpand_series_not_terminating` (NotSupported),
// grau > 64 ⇒ `hyperexpand_degree_over_budget` (ResourceLimit), parâmetro
// não-racional ⇒ `hyperexpand_parameters_not_rational`, b1/b2/b3/b4 polo
// (inteiro <= 0) ⇒ `hyperexpand_c_pole`, argumento nulo ⇒
// `hyperexpand_invalid_expression` (InvalidArgument). Sem transformações
// nesta fatia: fora da terminação direta, recusa — nunca soma truncada
// como igualdade.
/**
 * @details Expande 5F4(a1, a2, a3, a4, a5; b1, b2, b3, b4; z) quando a série termina
 * (algum a_i inteiro <= 0, grau = min(-a_i) <= 64), via recorrência de
 * Pochhammer exata em ℚ.
 * @param a1 Primeiro parâmetro superior (racional).
 * @param a2 Segundo parâmetro superior (racional).
 * @param a3 Terceiro parâmetro superior (racional).
 * @param a4 Quarto parâmetro superior (racional).
 * @param a5 Quinto parâmetro superior (racional).
 * @param b1 Primeiro parâmetro inferior (racional, não polo).
 * @param b2 Segundo parâmetro inferior (racional, não polo).
 * @param b3 Terceiro parâmetro inferior (racional, não polo).
 * @param b4 Quarto parâmetro inferior (racional, não polo).
 * @param z Argumento da série (racional ou símbolo).
 * @return Result com o polinômio exato, ou Error nomeado fora da fatia.
 */
SYMMATH_API Result<Expression> hyperexpand_5f4(const Expression& a1, const Expression& a2,
                                               const Expression& a3, const Expression& a4,
                                               const Expression& a5, const Expression& b1,
                                               const Expression& b2, const Expression& b3,
                                               const Expression& b4, const Expression& z);

/**
 * @details Indica se a expressão é um nó de somatório.
 * @param expression expressão examinada
 * @return True somente para esse tipo de nó.
 */
SYMMATH_API bool is_sum_node(const Expression& expression);
/**
 * @details Indica se a expressão é um nó de produtório.
 * @param expression expressão examinada
 * @return True somente para esse tipo de nó.
 */
SYMMATH_API bool is_product_node(const Expression& expression);
/**
 * @details Indica se a expressão é um nó de coeficiente binomial.
 * @param expression expressão examinada
 * @return True somente para esse tipo de nó.
 */
SYMMATH_API bool is_binomial(const Expression& expression);
/**
 * @details Acessores estruturais: Expression() nulo quando o nó está malformado (arity/lista).
 * @return Expression produzido pela operação.
 */
SYMMATH_API Expression sum_term(const Expression& node);
/**
 * @details Lê o índice de um nó de somatório.
 * @param node nó de somatório/produtório
 * @return Expressão lida; nula quando o nó está malformado.
 */
SYMMATH_API Expression sum_index(const Expression& node);
/**
 * @details Lê o limite inferior de um nó de somatório.
 * @param node nó de somatório/produtório
 * @return Expressão lida; nula quando o nó está malformado.
 */
SYMMATH_API Expression sum_lower(const Expression& node);
/**
 * @details Lê o limite superior de um nó de somatório.
 * @param node nó de somatório/produtório
 * @return Expressão lida; nula quando o nó está malformado.
 */
SYMMATH_API Expression sum_upper(const Expression& node);
/**
 * @details Lê o termo de um nó de produtório.
 * @param node nó de somatório/produtório
 * @return Expressão lida; nula quando o nó está malformado.
 */
SYMMATH_API Expression product_term(const Expression& node);
/**
 * @details Lê o índice de um nó de produtório.
 * @param node nó de somatório/produtório
 * @return Expressão lida; nula quando o nó está malformado.
 */
SYMMATH_API Expression product_index(const Expression& node);
/**
 * @details Lê o limite inferior de um nó de produtório.
 * @param node nó de somatório/produtório
 * @return Expressão lida; nula quando o nó está malformado.
 */
SYMMATH_API Expression product_lower(const Expression& node);
/**
 * @details Lê o limite superior de um nó de produtório.
 * @param node nó de somatório/produtório
 * @return Expressão lida; nula quando o nó está malformado.
 */
SYMMATH_API Expression product_upper(const Expression& node);

enum class SumStatus { Evaluated, UnevaluatedPreserved, Divergent, RefusedOutOfFamily };

struct SumOutcome {
  Expression value;        // Evaluated: forma fechada; UnevaluatedPreserved: nó Sum; senão nulo
  SumStatus status = SumStatus::RefusedOutOfFamily;
  FailureKind failure = FailureKind::NotSupported;
  Assumptions conditions;  // hipóteses sob as quais a forma fechada vale (viajam do chamador)

/**
 * @details Indica se o resultado de somatório foi avaliado em forma fechada sem falha estrutural.
 * @note True quando status é Evaluated, failure é None e value não é nula.
 */
  SYMMATH_API bool resolved() const { return status == SumStatus::Evaluated && failure == FailureKind::None &&
                                        !value.is_null(); }
/**
 * @details Indica se o resultado de somatório foi preservado sem avaliação em vez de descartado.
 * @note True quando status é UnevaluatedPreserved e value não é nula.
 */
  SYMMATH_API bool preserved() const { return status == SumStatus::UnevaluatedPreserved && !value.is_null(); }
};

/**
 * @details Avalia Σ_{index=lower}^{upper} term. `upper` pode ser positive_infinity().
 * @return SumOutcome produzido pela operação.
 * @note Índice não-símbolo ou limites nulos são entrada inválida (reject); limites fora das
 * famílias prováveis preservam o nó em vez de expandir milhares de termos.
 */
SYMMATH_API SumOutcome evaluate_sum(const Expression& term, const Expression& index,
                                    const Expression& lower, const Expression& upper,
                                    const Assumptions& hypotheses = {});

/**
 * @details Múltiplos índices: ranges[0] é o MAIS INTERNO (avaliado primeiro); ranges.back() o mais externo.
 * @return SumOutcome produzido pela operação.
 * @note Cada nível substitui o índice avaliado antes de subir. Vazio ⇒ entrada inválida.
 */
SYMMATH_API SumOutcome evaluate_sum_multi(const Expression& term,
                                          const std::vector<SumRange>& ranges,
                                          const Assumptions& hypotheses = {});

enum class ProductStatus { Evaluated, UnevaluatedPreserved, RefusedOutOfFamily };

struct ProductOutcome {
  Expression value;        // Evaluated: forma fechada; UnevaluatedPreserved: nó Product; senão nulo
  ProductStatus status = ProductStatus::RefusedOutOfFamily;
  FailureKind failure = FailureKind::NotSupported;

/**
 * @details Indica se o resultado de produtório foi avaliado em forma fechada sem falha estrutural.
 * @note True quando status é Evaluated, failure é None e value não é nula.
 */
  SYMMATH_API bool resolved() const { return status == ProductStatus::Evaluated && failure == FailureKind::None &&
                                        !value.is_null(); }
/**
 * @details Indica se o resultado de produtório foi preservado sem avaliação em vez de descartado.
 * @note True quando status é UnevaluatedPreserved e value não é nula.
 */
  SYMMATH_API bool preserved() const { return status == ProductStatus::UnevaluatedPreserved && !value.is_null(); }
};

/**
 * @details Avalia Π_{index=lower}^{upper} term (finitas: constante, geométrica, razão telescópica (k+a)/(k+a+1), polinômio linear (k+a) via gamma, avaliação direta com teto local).
 * @return ProductOutcome produzido pela operação.
 * @note Supera infinito ⇒ preservação (produtos infinitos fora desta fatia).
 */
SYMMATH_API ProductOutcome evaluate_product(const Expression& term, const Expression& index,
                                            const Expression& lower, const Expression& upper);

enum class ConvergenceVerdict { Converges, ConvergesAbsolutely, Diverges, Unknown };
enum class ConvergenceTest { None, TermTest, RatioTest, RootTest, IntegralTest, ComparisonTest,
                             LeibnizTest, CauchyCriterion };

struct ConvergenceOutcome {
  ConvergenceVerdict verdict = ConvergenceVerdict::Unknown;
  ConvergenceTest test = ConvergenceTest::None;
  FailureKind failure = FailureKind::NotSupported;   // None apenas com veredito provado
  Assumptions conditions;                              // hipóteses que o veredito usa (ex.: |r|<1)

/**
 * @details Indica se a análise de convergência chegou a um veredito provado sem falha estrutural.
 * @note True quando verdict não é Unknown e failure é None.
 */
  SYMMATH_API bool proven() const { return verdict != ConvergenceVerdict::Unknown && failure == FailureKind::None; }
};

/**
 * @details Análise de convergência de Σ_{index=lower}^{upper} term (default 1..∞).
 * @return ConvergenceOutcome produzido pela operação.
 * @note Testes: termo nulo (necessidade), p-série (integral), razão, raiz, Leibniz (alternada),
 * comparação (multiplicador literal de família conhecida). Sem prova ⇒ Unknown nomeado.
 */
SYMMATH_API ConvergenceOutcome convergence_analysis(const Expression& term, const Expression& index,
                                                    const Expression& lower = number(1),
                                                    const Expression& upper = positive_infinity(),
                                                    const Assumptions& hypotheses = {});
/**
 * @details Devolve o literal diagnóstico estável do veredito de convergência indicado.
 * @param verdict veredito a nomear
 * @return Literal em snake_case (ex.: "converges_absolutely"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* convergence_verdict_name(ConvergenceVerdict verdict);
/**
 * @details Devolve o literal diagnóstico estável do teste de convergência indicado.
 * @param test test a nomear
 * @return Literal em snake_case (ex.: "cauchy_criterion"); valor fora do enum cai em "?".
 */
SYMMATH_API const char* convergence_test_name(ConvergenceTest test);

// --- Diferencas finitas [C-F19] ----------------------------------------------
// Operador de diferenca Delta_h f(x) = f(x+h) - f(x) (h simbolico ou literal;
// default h=1). A iteracao e a diferenca de ordem n: Delta_h^n f(x). Fatia
// declarada: forma FORMAL por substituicao + dobra exata (equivalencia
// provada por equivalent() nos testes); nenhum valor numerico e publicado.
// Ordem negativa e entrada invalida (Result com InvalidArgument, espelho de
// differentiate(..., ordem)); ordem 0 e identidade. Teto local de ordem 64.
/**
 * @details Diferenca finita de primeira ordem Delta_step f(x) = f(x+step) - f(x).
 * @return Expressao produzida pela operação; nula para operando nulo.
 */
SYMMATH_API Expression finite_difference(const Expression& f, const Expression& variable,
                                         const Expression& step = number(1));
/**
 * @details Diferenca finita de ordem `order`: Delta_step^order f(x) (0 = identidade).
 * @return Result com a diferenca, ou Error InvalidArgument para ordem negativa/nula.
 */
SYMMATH_API Result<Expression> finite_difference(const Expression& f, const Expression& variable,
                                                 const Expression& step, long long order);

// --- Gosper/Guess [C-F19] -----------------------------------------------------
// Gosper (soma indefinida hipergeometrica com certificado polinomial) para
// termos cuja razao T(k+1)/T(k) e funcao racional em k de coeficientes em Q:
// fatora a razao na forma de Gosper r(k) = A(k)/B(k) * C(k+1)/C(k), com
// gcd(A(k), B(k+1)) = 1 apos a extracao de deslocamentos (e gcd(A,B) = 1),
// resolve a equacao polinomial A(k) X(k+1) - B(k-1) X(k) = C(k) para X
// polinomial de grau limitado, e publica S(k) = R(k) T(k) com
// R(k) = B(k-1) X(k)/C(k), VERIFICADO pela diferenca S(k+1)-S(k) == T(k)
// calculada sobre a razao racional (numerador identicamente nulo). Sem
// certificado dentro do teto de grau: recusa nomeada
// `gosper_no_telescoping_certificate` (ausencia honesta, nunca palpite).
// Guess (adivinhacao de recorrencia/forma fechada) segue como recusa nomeada.
struct GosperOutcome {
  Expression value;  // resolvido: S(k), o certificado telescopico (S(k+1)-S(k) == term)
  Expression ratio;  // resolvido: R(k) racional em `index`, com value == R(k) * term
  bool verified = false;  // resolvido: diferenca verificada por aritmetica racional exata
  FailureKind failure = FailureKind::NotSupported;
  const char* reason = "gosper_no_telescoping_certificate";

  SYMMATH_API bool resolved() const { return !value.is_null() && failure == FailureKind::None; }
};

/**
 * @details Gosper sobre o termo `term` em `index`: publica S(k) e R(k) verificados
 * quando a razao e racional de coeficientes em Q e o certificado existe;
 * caso contrario, recusa nomeada (`gosper_not_hypergeometric`,
 * `gosper_no_telescoping_certificate`, `gosper_verification_failed`, ...).
 * @return GosperOutcome produzido pela operação.
 */
SYMMATH_API GosperOutcome gosper(const Expression& term, const Expression& index);

struct GuessOutcome {
  Expression value;  // sempre nula nesta fatia
  FailureKind failure = FailureKind::NotSupported;
  const char* reason = "guess_outside_slice";

  SYMMATH_API bool resolved() const { return !value.is_null() && failure == FailureKind::None; }
};

/**
 * @details Guess sobre o termo `term` em `index` — recusa nomeada `guess_outside_slice` (residual L).
 * @return GuessOutcome produzido pela operação; nunca publica valor.
 */
SYMMATH_API GuessOutcome guess(const Expression& term, const Expression& index);

// --- Toolkit modular e combinatório exato [L-MOD] ----------------------------
// Núcleo sobre Integer (nunca double): coeficientes por laço multiplicativo
// exato, primalidade por trial division com orçamento nomeado, inverso/CRT por
// Euclides estendido. Recusas nomeadas via `reason` (FailureKind InvalidArgument
// para domínio, ResourceLimit para orçamento); k > n vale 0 (Lemma 7.32),
// não é recusa. Faces `long long` são wrappers finos da face Integer.
struct BinomialResult {
  Integer value;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  ProofOrigin origin = ProofOrigin::Unverified;
  /// True quando o cálculo do coeficiente binomial gerou uma falha.
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};
struct FactorialResult {
  Integer value;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  ProofOrigin origin = ProofOrigin::Unverified;
  /// True quando o cálculo do fatorial gerou uma falha.
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};
struct MultinomialResult {
  Integer value;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  ProofOrigin origin = ProofOrigin::Unverified;
  /// True quando o cálculo do coeficiente multinomial gerou uma falha.
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Coeficiente binomial C(n, k) exato em Integer; k > n vale 0.
 * @return BinomialResult; n ou k negativo é InvalidArgument "binomial_negative_argument".
 */
SYMMATH_API BinomialResult binomial_coefficient(const Integer& n, const Integer& k);
/**
 * @details Coeficiente binomial C(n, k) exato (face long long).
 * @return BinomialResult com as mesmas recusas da face Integer.
 */
SYMMATH_API BinomialResult binomial_coefficient(long long n, long long k);
/**
 * @details Fatorial n! exato em Integer.
 * @return FactorialResult; n negativo é InvalidArgument "factorial_negative".
 */
SYMMATH_API FactorialResult factorial(const Integer& n);
/**
 * @details Fatorial n! exato (face long long).
 * @return FactorialResult com as mesmas recusas da face Integer.
 */
SYMMATH_API FactorialResult factorial(long long n);
/**
 * @details Coeficiente multinomial n!/(k1!...km!) exato; a soma das partes deve ser n.
 * @return MultinomialResult; soma diferente é InvalidArgument "multinomial_sum_mismatch".
 */
SYMMATH_API MultinomialResult multinomial_coefficient(const Integer& n,
                                                       const std::vector<Integer>& parts);
/**
 * @details Coeficiente multinomial com n derivado da soma das partes.
 * @return MultinomialResult com as mesmas recusas da face com n explícito.
 */
SYMMATH_API MultinomialResult multinomial_coefficient(const std::vector<Integer>& parts);
/**
 * @details Coeficiente multinomial n!/(k1!...km!) exato (face long long).
 * @return MultinomialResult com as mesmas recusas da face Integer.
 */
SYMMATH_API MultinomialResult multinomial_coefficient(long long n,
                                                       const std::vector<long long>& parts);
/**
 * @details Coeficiente multinomial com n derivado da soma das partes (face long long).
 * @return MultinomialResult com as mesmas recusas da face Integer.
 */
SYMMATH_API MultinomialResult multinomial_coefficient(const std::vector<long long>& parts);

struct PowModResult {
  Integer value;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  ProofOrigin origin = ProofOrigin::Unverified;
  /// True quando a potência modular gerou uma falha.
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Potência modular base^exp mod modulus por square-and-multiply exato.
 * @return PowModResult; modulus <= 0 é "mod_pow_nonpositive_modulus" e exp < 0 é
 * "negative_exponent_needs_inverse" (sem redução silenciosa do expoente).
 */
SYMMATH_API PowModResult mod_pow(const Integer& base, const Integer& exponent, const Integer& modulus);
/**
 * @details Potência modular (face long long).
 * @return PowModResult com as mesmas recusas da face Integer.
 */
SYMMATH_API PowModResult mod_pow(long long base, long long exponent, long long modulus);

enum class PrimalityWitness : unsigned char { None, FactorFound, TrialDivisionBound };

struct PrimalityReport {
  bool is_prime = false;
  PrimalityWitness witness = PrimalityWitness::None;
  Integer certifier;  // divisor próprio achado, ou maior divisor testado (primo)
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  ProofOrigin origin = ProofOrigin::Unverified;
  /// True quando o teste de primalidade gerou uma falha.
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Primalidade por trial division determinística até sqrt(n), com
 * orçamento nomeado: "primeq_budget_exceeded" (ResourceLimit) em n grande.
 * @return PrimalityReport; n negativo é InvalidArgument "primeq_negative";
 * 0 e 1 são não-primos decididos (failure None, witness None).
 */
SYMMATH_API PrimalityReport primeQ(const Integer& n);
/**
 * @details Primalidade (face long long).
 * @return PrimalityReport com as mesmas recusas da face Integer.
 */
SYMMATH_API PrimalityReport primeQ(long long n);
/**
 * @details Conveniência booleana de primeQ: true somente com prova (failure None).
 * @return true se e somente se n é primo provado por trial division.
 */
SYMMATH_API bool is_prime(const Integer& n);
/**
 * @details Conveniência booleana de primeQ (face long long).
 * @return true se e somente se n é primo provado por trial division.
 */
SYMMATH_API bool is_prime(long long n);

struct ModularInverseResult {
  Integer inverse;
  Integer gcd_value;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  ProofOrigin origin = ProofOrigin::Unverified;
  /// True quando o cálculo do inverso modular gerou uma falha.
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Inverso modular de a mod n em [0, n) via Euclides estendido.
 * @return ModularInverseResult; gcd(a, n) != 1 é InvalidArgument "not_coprime"
 * com gcd_value evidenciado; n <= 0 é "modular_inverse_nonpositive_modulus".
 */
SYMMATH_API ModularInverseResult modular_inverse(const Integer& a, const Integer& n);
/**
 * @details Inverso modular (face long long).
 * @return ModularInverseResult com as mesmas recusas da face Integer.
 */
SYMMATH_API ModularInverseResult modular_inverse(long long a, long long n);

struct EulerPhiResult {
  Integer value;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  ProofOrigin origin = ProofOrigin::Unverified;
  /// True quando o cálculo de phi(n) gerou uma falha.
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Função totiente de Euler phi(n) por fatoração completa (trial division).
 * @return EulerPhiResult; n <= 0 é InvalidArgument "euler_phi_nonpositive";
 * orçamento de fatoração é ResourceLimit "factorization_incomplete".
 */
SYMMATH_API EulerPhiResult euler_phi(const Integer& n);
/**
 * @details Função totiente de Euler (face long long).
 * @return EulerPhiResult com as mesmas recusas da face Integer.
 */
SYMMATH_API EulerPhiResult euler_phi(long long n);

struct CrtResult {
  Integer solution;
  Integer uniqueness_modulus;  // produto (coprimos) ou mmc (geral)
  std::size_t congruences_satisfied = 0;
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
  ProofOrigin origin = ProofOrigin::Unverified;
  /// True quando a resolução do sistema de congruências gerou uma falha.
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Sistema de congruências x ≡ residues[i] (mod moduli[i]) por fusão
 * iterativa; módulos não-coprimos têm solvabilidade decidida por divisibilidade
 * e unicidade só mod mmc. Solução normalizada em [0, mmc).
 * @return CrtResult; insolúvel é InvalidArgument "crt_insoluble".
 */
SYMMATH_API CrtResult chinese_remainder(const std::vector<Integer>& residues,
                                        const std::vector<Integer>& moduli);
/**
 * @details Sistema de congruências (face long long).
 * @return CrtResult com as mesmas recusas da face Integer.
 */
SYMMATH_API CrtResult chinese_remainder(const std::vector<long long>& residues,
                                        const std::vector<long long>& moduli);

}  // namespace symmath
