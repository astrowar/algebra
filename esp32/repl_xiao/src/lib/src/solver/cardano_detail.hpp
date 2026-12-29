// cardano_detail.hpp — primitivas de Cardano/Ferrari para o solver EXATO (unidade privada
// interna, consumida por src/solver/solve.cpp). Nada aqui é API publica.
//
// Cobertura algorítmica (fila §2 item #8 do plano de conformidade):
//   * cubicas sobre Q: depressegamento x = t − B/3, discriminante Δ = −4p³ − 27q² e os três
//     ramos — casus irreducibilis (Δ>0, tres reais por cos/arccos), um-real (Cardano por
//     radicais de cubo) e raizes multiplas racionais (Δ=0);
//   * quarticas: forma bicadrática (so potencias pares => quadratica em x² com radicais
//     aninhados) e Ferrari via resolvente cubica quando ela tem raiz racional QUADRADA
//     (decomposicao em duas quadraticas de coeficientes racionais);
//   * sondagem de raizes racionais (Ruffini por divisores) compartilhada pela deflacao;
//   * reconstrucao de Expressao a partir de polinômio denso (payload de root_of).
// Toda aritmetica passa por canon_rat_* (internal/poly_canon); radicais pelas fabricas do core
// (sqrt = pow(...,1/2); raiz de cubo = pow(...,1/3) — convencao documentada no .cpp).
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"
#include "internal/canon_flat_map.hpp"   // [MAP-VECTOR] contêiner da casa (vector ordenado de pairs)
#include "solver/solve_detail.hpp"   // DensePoly e primitivas de Ruffini/radicais do mesmo modulo

namespace symmath {
namespace solver_detail {

// [MAP-VECTOR arbitragem do dono] O antigo std::set<Rational> puxava a máquina _Rb_tree; o
// conjunto vira par {chave, chave} no contêiner da casa: mesma ordem determinística (léxica),
// busca binária + inserção ordenada, chaves únicas. Custo honesto: 2×sizeof(Rational) por entrada
// em coleções de decenas — irrelevante frente à remoção da árvore do link.
using RationalTriedSet = flat_ordered_map<Rational, Rational>;

// Resultado tipado da sondagem de raizes racionais: root ausente com capped=false prova que
// NAO ha raiz racional entre os candidatos; capped=true means teto alcancado (ausencia honesta,
// nao lista truncada disfarçada). `tried` evita re-encontrar a mesma raiz apos deflacoes.
struct RationalProbe {
  std::optional<Rational> root;
  bool capped = false;
};

/**
 * @details Prova raízes racionais de um polinômio denso testando candidatos de divisores, sem repetir raízes já tentadas.
 * @param poly polinômio a sondar
 * @param tried raízes já tentadas, para não re-encontrá-las após deflação
 * @param trial_limit teto de tentativas
 * @return raiz racional encontrada, ou ausência; teto atingido é sinalizado separadamente de ausência provada.
 */
RationalProbe probe_rational_root(const DensePoly& poly, const RationalTriedSet& tried,
                                  std::size_t trial_limit);

// Cubica monizada e depressegada: x = t − shift transforma ax³+bx²+cx+d em t³+pt+q.
struct DepressedCubic {
  Rational shift;   // B/3: raiz_de_x = raiz_de_t − shift
  Rational p;
  Rational q;
  Rational delta;   // discriminante do polinomio: −4p³ − 27q² (sinal classifica o ramo)
};

enum class CubicCase {
  ThreeRealTrig,   // delta > 0: tres reais distintas (casus irreducibilis)
  OneRealRadical,  // delta < 0: uma real (Cardano) + par complexo conjugado [GAP D28]
  MultipleRational // delta == 0: raizes racionais com multiplicidade
};

/**
 * @details Depressa uma cúbica monizada pela substituição x = t − shift, reduzindo-a à forma t³ + pt + q.
 * @param coeffs coeficientes da cúbica em grau crescente
 * @return forma depressada com discriminante, ou nullopt quando o grau não é exatamente 3.
 */
std::optional<DepressedCubic> depress_cubic(const DensePoly& coeffs);

/**
 * @details Classifica uma cúbica depressada pelo sinal do discriminante, indicando se há três raízes reais distintas, uma real por Cardano ou raízes múltiplas racionais.
 * @param form cúbica depressada com discriminante calculado
 * @return caso da cúbica correspondente ao sinal do discriminante.
 */
CubicCase classify_cubic(const DepressedCubic& form);

/**
 * @details Calcula as três raízes reais de uma cúbica depressada com discriminante positivo na forma trigonométrica com arccos, des-deprimidas para a variável original.
 * @param form cúbica depressada do caso de três raízes reais
 * @return três raízes reais como expressões exatas.
 */
std::vector<Expression> cubic_three_real_roots(const DepressedCubic& form);

/**
 * @details Calcula a única raiz real de uma cúbica depressada com discriminante negativo por radicais de cubo aninhados.
 * @param form cúbica depressada do caso de uma raiz real
 * @return raiz real única; nullopt quando o caso não fecha.
 */
std::optional<Expression> cubic_one_real_root(const DepressedCubic& form);

/**
 * @details Calcula as três raízes de uma cúbica depressada com discriminante negativo: a real e o
 * par conjugado complexo construído dos mesmos termos de Cardano via ω = e^{2πi/3} (gap D28).
 * @param form cúbica depressada do caso de uma raiz real
 * @return raiz real seguida do par conjugado; nullopt quando um lado de Cardano é zero.
 */
std::optional<std::vector<Expression>> cubic_roots_one_real(const DepressedCubic& form);

/**
 * @details Calcula as raízes racionais de uma cúbica depressada com discriminante zero, incluindo o caso triplo quando p e q são zero.
 * @param form cúbica depressada com discriminante zero
 * @return raiz simples e dupla, ou raiz tripla, todas racionais.
 */
std::vector<Expression> cubic_multiple_roots(const DepressedCubic& form);

/**
 * @details Indica se um polinômio é uma quártica bicadrática: grau exatamente 4 com todos os termos ímpares nulos.
 * @param coeffs coeficientes do polinômio em grau crescente
 * @return true somente para forma px⁴ + rx² + s de grau 4.
 */
bool is_even_quartic(const DensePoly& coeffs);

/**
 * @details Calcula as raízes de uma quártica bicadrática resolvendo a quadrática em y = x² e tomando ±√y, com radicais aninhados quando y não é quadrado racional perfeito.
 * @param coeffs coeficientes da bicadrática
 * @param real_only se deve filtrar raízes complexas
 * @return raízes encontradas; nullopt quando algum y exige radicais complexos.
 * @note y < 0 vira par complexo ±i√|y|, filtrado quando real_only.
 */
std::optional<std::vector<Expression>> even_quartic_roots(const DensePoly& coeffs, bool real_only);

/**
 * @details Fatora uma quártica genérica pelo método de Ferrari quando a resolvente cúbica tem raiz racional positiva quadrada, decompondo-a em duas quadráticas racionais.
 * @param coeffs coeficientes da quártica
 * @param trial_limit teto de tentativas na sondagem da resolvente
 * @return quatro raízes por fórmula quadrática; nullopt fora do caso de resolvente racional quadrada.
 */
std::optional<std::vector<Expression>> ferrari_rational_factorization(
    const DensePoly& coeffs, std::size_t trial_limit);

/**
 * @details Calcula as raízes de uma quártica redutível sobre racionais sem raízes racionais, por fatoração inteira explícita em duas quadráticas.
 * @param coeffs coeficientes da quártica
 * @param trial_limit teto de tentativas na busca da fatoração
 * @return quatro raízes somente após verificação da expansão coeficiente a coeficiente contra o polinômio original; nullopt fora do caso ou com teto atingido.
 */
std::optional<std::vector<Expression>> rational_quartic_factor_roots(
    const DensePoly& coeffs, std::size_t trial_limit);

// [GAP-AO/SHC-080 fatia-ii] Fatoração EXPLÍCITA da quartica redutível sobre Q em DUAS quadráticas
// MÔNICAS de coeficientes racionais: normalizar(p) == first·second com cada um na forma x²+βx+γ
// (grau crescente, size==3). Reutiliza o MESMO testemunho verificado de
// rational_quartic_factor_roots (escala por L + busca exaustiva + guarda de expansão
// coeficiente-a-coefficiente); a técnica permanece DONA-ÚNICA aqui. O consumidor (rota de
// integração, DEC-63 iii) deve reverificar localmente antes de publicar — nunca confiar no
// testemunho sem verificação; fora do caso nullopt (ausência honesta, GAP-AI/AK fechados).
struct RationalQuarticFactorization {
  DensePoly first;   // mônico crescente [c/L², b/L, 1]
  DensePoly second;  // mônico crescente [e/L², d/L, 1]
};
/**
 * @details Fatora explicitamente uma quártica redutível sobre racionais em duas quadráticas mônicas de coeficientes racionais, em grau crescente.
 * @param coeffs coeficientes da quártica
 * @param trial_limit teto de tentativas na busca da fatoração
 * @return fatoração mônica verificada, ou nullopt quando o caso não fecha.
 */
std::optional<RationalQuarticFactorization> rational_quartic_q_factors(
    const DensePoly& coeffs, std::size_t trial_limit);

// [SLD-03] Certificado de estrutura aritmetica (unidade privada): informa a POSSE de rotulos
// RootOf sem alterar a emissao por si. Vereda sonoro:
//   Irreducible          — PROVADO irredutivel sobre Q (graus 2-3: sem raiz racional basta por
//                          argumento de grau; quartico: busca EXAUSTIVA de fatoracao quadratica
//                          inteira falhou — Gauss: monico-em-Z redutivel => fator monoico inteiro);
//   HasRationalRoot      — testemunha racional encontrada (deflaciona como sempre);
//   HasQuadraticFactor   — quartico com fatoracao (s²+bs+c)(s²+ds+e) em Z[s];
//   UnprovenAtThisDegree — grau <2 ou >=5: NENHUM claim de irreducibilidade (Abel-Ruffini;
//                          a enumeração formal root_of nao depende dele — contrato proprio);
//   Capped               — teto de sondagem: ausencia por recurso, nunca palpite.
enum class PolyStructure {
  Irreducible,
  HasRationalRoot,
  HasQuadraticFactor,
  UnprovenAtThisDegree,
  Capped
};

/**
 * @details Certifica a estrutura aritmética de um polinômio: irreducibilidade, presença de raiz racional, fator quadrático ou ausência de conclusão no grau ou teto dado.
 * @param coeffs coeficientes do polinômio
 * @param trial_limit teto de tentativas de sondagem
 * @return estrutura certificada; teto atingido é ausência por recurso, nunca palpite de irreducibilidade.
 */
PolyStructure certify_polynomial_structure(const DensePoly& coeffs, std::size_t trial_limit);

/**
 * @details Reconstrói a expressão canônica de um polinômio denso na variável dada, de forma determinística.
 * @param coeffs coeficientes em grau crescente
 * @param var variável do polinômio
 * @return expressão do polinômio normalizado.
 */
Expression dense_to_expression(const DensePoly& coeffs, const Expression& var);

}  // namespace solver_detail
}  // namespace symmath