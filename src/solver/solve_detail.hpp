// solve_detail.hpp — primitivas polinomiais do solver EXATO (unidade privada interna).
//
// NAO e API publica. Consumido por src/solver/solve.cpp (solver-symbolic) e por
// src/linalg/eigen.cpp (autovalores ate grau 2 usam o MESMO machinery de raizes, conforme
// registrado em API.md). Toda aritmetica passa por canon_rat_* (internal/poly_canon) e toda
// normalizacao polinomial por canon_polynomial — nenhuma segunda verdade vive aqui.
#pragma once

#include <cstddef>
#include <limits>
#include <optional>
#include <string>
#include <vector>

#include "internal/dense_rat_poly.hpp"   // densepoly::Dense — dono único do polinômio denso em Q
#include "internal/sqrt_detail.hpp"   // [D6-move] shared exact-sqrt primitives (forwarding below)
#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {
namespace solver_detail {

// Polinomio univariado denso: coeficientes em grau CRESCENTE; vazio == identicamente zero.
// Alias do tipo ÚNICO (densepoly::Dense): antes era um typedef duplicado idêntico aqui e em
// dense_rat_poly.hpp — identidade de tipo agora, não apenas igualdade estrutural (T6/SC-01).
using DensePoly = densepoly::Dense;

// Raiz de um polinomio de grau >= 1 com todos os coeficientes racionais.
struct RootFinding {
  std::vector<Expression> roots;   // ordem deterministica (ver solve.cpp)
  FailureKind failure = FailureKind::None;
  // true quando o conjunto é PARTCIAL por construção (ex.: Cardano de delta<0 devolve só a
  // raiz real; o par complexo conjugado é gap D28). Quem consome deve reportar status!=Complete.
  bool partial = false;
};

/**
 * @details Calcula a raiz quadrada exata de um racional quando numerador e denominador são quadrados perfeitos.
 * @param value racional a extrair a raiz
 * @return raiz exata, ou nullopt quando não existe raiz racional.
 */
std::optional<Rational> exact_sqrt(const Rational& value);

/**
 * @details Calcula o maior inteiro cuja quadrada não excede o valor dado, para inteiros de precisão arbitrária.
 * @param value inteiro a extrair a raiz inteira
 * @return piso da raiz quadrada.
 */
Integer isqrt_floor(const Integer& value);

/**
 * @details Enumera os divisores positivos do valor absoluto de um inteiro em ordem crescente, com teto de tentativas.
 * @param value inteiro cujos divisores são enumerados
 * @param limit teto de tentativas
 * @return divisores em ordem crescente; nullopt quando o teto é estourado, em vez de lista truncada.
 */
std::optional<std::vector<Rational>> divisor_candidates(const Integer& value, std::size_t limit);

/**
 * @details Constrói a expressão canônica de coeff · √radicand, com radicando livre de fatores quadrados perfeitos e quadrados perfeitos devolvidos como racionais puros.
 * @param coeff coeficiente racional do radical
 * @param radicand radicando racional
 * @return expressão do radical na forma canônica, ou nullopt para coeficiente zero.
 * @note Apenas radicais racionais passam por aqui; radicais simbólicos mantêm o radicando intacto.
 */
std::optional<Expression> signed_sqrt(const Rational& coeff, const Rational& radicand);

/**
 * @details Aplica a fórmula quadrática exata a ax² + bx + c com a diferente de zero, devolvendo raízes racionais, com radicais ou complexas.
 * @param a coeficiente do termo quadrático
 * @param b coeficiente do termo linear
 * @param c termo constante
 * @return raízes exatas.
 * @note Filtragem por domínio é papel do chamador.
 */
std::vector<Expression> quadratic_roots(const Rational& a, const Rational& b, const Rational& c);

/**
 * @details Lê uma expressão como quadrática paramétrica Ax² + Bx + C com coeficientes livres da variável e devolve as duas formas fechadas por Bhaskara simbólico.
 * @param expr expressão a ler como quadrática
 * @param var variável quadrática
 * @return duas formas fechadas, sinal negativo primeiro; nullopt quando o grau não é exatamente 2 ou a líder é estruturalmente zero.
 */
std::optional<std::vector<Expression>> parametric_quadratic_roots(const Expression& expr,
                                                                 const Expression& var);

/**
 * @details Produz as condições formais da leitura quadrática paramétrica, publicando nonzero da líder quando ela contém símbolos livres que podem degenerar a equação.
 * @param expr expressão a ler como quadrática
 * @param var variável quadrática
 * @return hipóteses publicáveis, vazias quando a líder é literal; nullopt fora da leitura paramétrica quadrática.
 */
std::optional<Assumptions> parametric_formal_conditions(const Expression& expr,
                                                       const Expression& var);

// [F1-2 sub-lote POLY] Linear simbólico grau-1 — caso degenerado da Bhaskara formal (SLD-02):
// lê expr como A·x+B com coeficientes Expressões LIVRES de var; fecha apenas quando o grau em x
// é exatamente 1 e a lider A não é estruturalmente zero. Devolve a raiz única (-B)/A montada
// pelos operadores canônicos do core MAIS as conditions: Nonzero(A) quando A menciona símbolo
// livre (caso degenerado A=0 coberto, DEC-09=A coerente com SOLV-002); vazio quando a lider é
// literal (não-nulidade já provada por aritmética). nullopt fora do caso — quem chama preserva
// a ausência anterior intacta (Bhaskara grau-2, dobra trig, NotSupported honesto).
struct ParametricLinearRoot {
  Expression root;        // (-B)/A em operadores canônicos (forma estrutural única)
  Assumptions conditions; // Nonzero(lider) quando há símbolo livre; vazio caso contrário
};
/**
 * @details Lê uma expressão como linear paramétrica Ax + B com coeficientes livres da variável e devolve a raiz única com condições quando a líder contém símbolos livres.
 * @param expr expressão a ler como linear
 * @param var variável linear
 * @return raiz única (−B)/A com condições nonzero da líder quando aplicável; nullopt quando o grau não é exatamente 1.
 */
std::optional<ParametricLinearRoot> parametric_linear_root(const Expression& expr,
                                                          const Expression& var);

// [F1-1 sub-lote POLY] Equações RACIONAIS simples: leitura reducente de uma diferença
// lhs−rhs como função racional exato (dono único: canon_rational_form/CONS-01) + coleta
// genérica dos denominadores originais da AST (padrão anti-SOLV-003: bases de potências de
// expoente inteiro negativo, primeira-aparição, teto honesto — nunca lookup de forma famosa).
// Semântica dos campos:
//   * zero_denominator: algum denominador coletado é LITERALMENTE zero ⇒ domínio classicamente
//     vazio por construção (quem chama publica recusa explícita, jamais silencia);
//   * numerator: P(x) denso em grau crescente restrito ao átomo var (coeficientes racionais);
//     VAZIO <=> P≡0 (identidade racional nos domínios); nullopt <=> não redutiveis a polinômio
//     em var (átimos livres extras/tetos) — quem chama preserva a camada anterior intacta;
//   * denominators: denominadores originais (ordem de primeira aparição) para publicar as
//     condições nonzero(denom_i) do domínio da solução.
struct RationalEquationForm {
  bool zero_denominator = false;
  std::optional<DensePoly> numerator;
  std::vector<Expression> denominators;
};
/**
 * @details Lê uma diferença lhs − rhs como função racional exata, coletando os denominadores originais da árvore para publicar as condições de domínio.
 * @param difference diferença a reduzir a forma racional
 * @param var variável do numerador
 * @return numerador polinomial denso com denominadores originais, ou nullopt quando não é redutível a polinômio na variável.
 */
std::optional<RationalEquationForm> rational_equation_form(const Expression& difference,
                                                           const Expression& var);

// N1/OPCAO_B — CASUS por sign-do-discriminant sob hypotheses explicitas. Exige no canal de
// conditions: Nonzero(lider A), Real(cada simbolo livre dos coeficientes) e uma claim
// Greater/Less/Equal casando D = B^2 - 4AC com zero ate normalizacao polinomial (ou D ≡ 0).
// Devolve as raizes fechadas do casus (D>0 par generico; D=0 raiz dupla; D<0 par conjugado
// Complex) MAIS as hypothesis consumidas para publicar. nullopt quando nenhuma claim aplicavel
// existe — o chamador entao preserva o comportamento formal+Unknown de SLD-02 intacto.
struct CasedQuadratic {
  std::vector<Expression> roots;   // par/dupla fechada conforme o casus
  Assumptions conditions;          // hypothesis declaradas consumidas (nonzero + real + sign)
};
/**
 * @details Calcula as raízes fechadas de uma quadrática paramétrica sob hipóteses explícitas sobre o sinal do discriminante e a não nulidade da líder.
 * @param expr expressão a ler como quadrática
 * @param var variável quadrática
 * @param assumptions hipóteses de nonzero, realismo e sinal do discriminante
 * @return par ou dupla fechada com as hipóteses consumidas; nullopt quando nenhuma hipótese aplicável existe.
 */
std::optional<CasedQuadratic> cased_quadratic_roots(const Expression& expr, const Expression& var,
                                                    const Assumptions& assumptions);

/**
 * @details Normaliza uma expressão como polinômio univariado na variável dada, com coeficientes sempre racionais, opcionalmente descartando cedo quando o grau exato passa do teto.
 * @param expr expressão a normalizar
 * @param var variável do polinômio
 * @param assumptions hipóteses sobre parâmetros
 * @param max_degree teto de grau para parada precoce; ilimitado por padrão
 * @return coeficientes densos em grau crescente, ou nullopt quando há outro átomo ou forma não polynomializável.
 */
std::optional<DensePoly> univariate_coeffs(const Expression& expr, const Expression& var,
                                           const Assumptions& assumptions,
                                           std::size_t max_degree =
                                               std::numeric_limits<std::size_t>::max());

// --- [SLD-03] Normalizacao e parts de RootOf (unidade privada; ZERO superficie publica nova) ---

/**
 * @details Normaliza um polinômio à forma mônica dividindo pelo coeficiente líder, usada como forma canônica de polinômios de famílias RootOf.
 * @param poly polinômio a monizar
 * @return polinômio mônico, ou nullopt quando o líder é zero.
 */
std::optional<DensePoly> normalize_monic(DensePoly poly);

// Parts minimas de um no RootOf(p, k): operandos tipados com indice integral exato.
struct RootOfParts {
  Expression polynomial;
  long long index = 0;
};
/**
 * @details Extrai as partes mínimas de um nó RootOf(p, k): polinômio e índice integral exato.
 * @param node nó RootOf a decompor
 * @return polinômio e índice, ou nullopt quando o nó não tem partes bem formadas.
 */
std::optional<RootOfParts> root_of_parts(const Expression& node);

/**
 * @details Determina o grau do polinômio sob um nó RootOf, exigindo um único átomo livre como incógnita.
 * @param node nó RootOf a inspecionar
 * @return grau do polinômio, ou nullopt para forma fora do domínio polinomial.
 */
std::optional<long long> root_of_degree(const Expression& node);

// Residuo EXATO de candidato racional: p(c) por Horner rationais decide Zero/NonZero sem
// tolerancia; forma nao polynomializavel => Undecided (ausencia honesta).
enum class PolynomialResidue { IsZero, IsNonZero, Undecided };
/**
 * @details Testa exatamente se um candidato racional zera uma expressão polinomial na variável, por avaliação de Horner racional.
 * @param expr expressão a testar
 * @param var variável da expressão
 * @param candidate candidato racional
 * @return zero, não zero ou indecidido quando a forma não é polynomializável.
 */
PolynomialResidue rational_residual_status(const Expression& expr, const Expression& var,
                                           const Rational& candidate);

// Dedup canonico entre duas familias RootOf: compara os polinominhos MONICIZADOS + aparados.
// Identical exige tambem o mesmo indice; SamePolynomial ignora o indice (mesma familia formal);
// Different prova familias distintas; Undecided = alguma parte fora do dominio.
enum class RootOfComparison { Identical, SamePolynomial, Different, Undecided };
/**
 * @details Compara duas famílias RootOf por seus polinômios monicizados e aparados, distinguindo famílias idênticas, com mesmo polinômio mas índice diferente, ou distintas.
 * @param left primeira família RootOf
 * @param right segunda família RootOf
 * @return relação entre as famílias; indecidido quando alguma parte está fora do domínio.
 */
RootOfComparison compare_root_of_families(const Expression& left, const Expression& right);

/**
 * @details Avalia um polinômio denso em grau crescente num ponto racional por Horner exato.
 * @param poly coeficientes em grau crescente
 * @param x ponto racional
 * @return valor do polinômio em x.
 */
Rational poly_value(const DensePoly& poly, const Rational& x);

/**
 * @details Deflaciona um polinômio dividindo por (x − root) quando o resto é exatamente zero.
 * @param poly polinômio a deflacionar
 * @param root raiz racional a remover
 * @return quociente, ou nullopt quando o resto não é exatamente zero.
 */
std::optional<DensePoly> deflate_by_root(DensePoly poly, const Rational& root);

}  // namespace solver_detail
}  // namespace symmath