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

// `allow_repeat`: a raiz recém-deflacionada pode ser sondada de novo (multiplicidade > 1);
// sem ele, o tried-set suprime re-sondagem e a multiplicidade ficava invisível ao laço.
RationalProbe probe_rational_root(const DensePoly& poly, const RationalTriedSet& tried,
                                  std::size_t trial_limit,
                                  std::optional<Rational> allow_repeat = std::nullopt);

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

// nullopt se o polinomio nao tem grau exatamente 3 ou o lider nao divide (impossivel sobre Q).
std::optional<DepressedCubic> depress_cubic(const DensePoly& coeffs);

CubicCase classify_cubic(const DepressedCubic& form);

// Ramo trigometrico: as tres raizes REAIS como arvores exatas
//   t_k = 2√(−p/3) · cos( (1/3)arccos( (3q/2p)√(−3/p) ) − 2πk/3 ), k = 0,1,2, des-deprimidas.
std::vector<Expression> cubic_three_real_roots(const DepressedCubic& form);

// Ramo de Cardano: a UNICA raiz real por radicais de cubo aninhados. O par complexo conjugado
// exige extensao complexa de cubos — permanece GAP declarado (D28/frente-D), nunca fabricado.
std::optional<Expression> cubic_one_real_root(const DepressedCubic& form);

// Ramo Δ=0: raiz simples 3q/p e dupla −3q/(2p) (ou tripla quando p=q=0), todas racionais.
std::vector<Expression> cubic_multiple_roots(const DepressedCubic& form);

// Quartica bicadrática: grau exatamente 4 com termos impares nulos (px⁴+rx²+s).
bool is_even_quartic(const DensePoly& coeffs);

// Raizes da bicadrática via quadratica em y=x²: cada y devolve ±√y (radicais aninhados quando
// y nao é racional perfeito). y<0 vira par complexo ±i√|y| — filtrado quando real_only.
// nullopt quando algum y é Complex node (fechamento exigiria radicais complexos — gap honesto).
std::optional<std::vector<Expression>> even_quartic_roots(const DensePoly& coeffs, bool real_only);

// Ferrari com resolvente racional: quartica generica deprima-se em t⁴+Pt²+Qt+R; a resolvente
// z³+2Pz²+(P²−4R)z−Q² tem raiz racional z0>0 QUADRADA => fatoracao (t²+st+u)(t²−st+v) com
// s,u,v racionais e quatro raizes por formula quadratica. nullopt fora desse caso (a extensao
// Q(√z0) e gap declarado — a ausencia é honesta, nunca inventada).
std::optional<std::vector<Expression>> ferrari_rational_factorization(
    const DensePoly& coeffs, std::size_t trial_limit);

// [GAP-AJ/SHC-065] Quartica REDUTÍVEL sobre Q sem raizes racionais: fatoracao inteira explicita
// (s^2+b s+c)(s^2+d s+e) por Gauss + duas formulas de Bhaskara nos fatores escalados por L.
// O testemunho só vira raizes apos verificacao de expansao coeficiente-a-coeficiente contra o
// polinomio ORIGINAL; fora do caso (irredutivel ou teto de sondagem) nullopt — a ausencia do
// roteador (NotSupported) permanece intacta e nunca vira palpite.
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

PolyStructure certify_polynomial_structure(const DensePoly& coeffs, std::size_t trial_limit);

// Polinomio denso (grau crescente) -> Expressao canonica na variavel dada. Payload de root_of:
// deterministico e estruturalmente igual ao polinômio normalizado de origem.
Expression dense_to_expression(const DensePoly& coeffs, const Expression& var);

}  // namespace solver_detail
}  // namespace symmath