// root_isolation.hpp — [STORM] Isolamento certificado de raízes REAIS de polinômios sobre Q[x].
//
// WHY THIS FILE EXISTS (card STORM do dono; DEC-FUT-01 em docs/consulta_wolfram_decisoes.md):
// o canal de desigualdades precisava de pontos críticos ALGÉBRICOS (raízes irracionais como ±√2)
// com CERTIFICADO EXATO — antes, solve(x^2-2>0,x) recusava <critical_points_not_rational>. O
// método é a cadeia de STURM sobre Q[x] (contagem de raízes DISTINTAS por variação de sinais),
// com bisseção dyádica dos intervalos de Cauchy e avaliação por Horner racional EXATO (dono único
// internal/dense_rat_poly — sem segunda verdade aritmética).
//
// CONTRATO DE EXATIDÃO (disciplina da casa — "ausência ≠ palpite"):
//   * os certificados são RACIONAIS: cada raiz sai com um RationalInterval [lo,hi]; raízes nunca
//     são aproximadas aqui (aproximação é papel do mundo ~ rotulado, nunca deste resultado);
//   * semântica de localização: raiz ∈ (lo,hi) ABERTO, ou raiz PONTO EXATA quando lo==hi
//     (point_exact) — raízes racionais saem como singletons;
//   * completude é alegação PROVADA: a contagem inicial de Sturm fecha TODO o eixo real dentro da
//     cota de Cauchy (complete=true ⇔ nenhuma raiz ficou fora);
//   * orçamento estourado vira recusa NOMEADA (SturmOverBudget / ResourceLimit), jamais silêncio
//     nem truncamento silencioso; polinômio nulo e forma fora de Q[átomo] também são nomeados.
#pragma once
#include "symmath/core/api.hpp"

#include <cstddef>
#include <vector>

#include "symmath/core/failure.hpp"
#include "symmath/core/interval.hpp"    // RationalInterval — certificado de localização em Q
#include "symmath/core/rational_value.hpp"

namespace symmath {

/* Causa tipada append-only das ausências estruturadas do isolamento (molde SolveRefusal /
 * IntegrationRefusal; literais canônicos ASCII em root_isolation_refusal_name()):
 *   None            -> sem recusa (resultado publicado);
 *   NotAPolynomial  -> a entrada não canonicaliza em Q[átomo] univariado (InvalidArgument);
 *   ZeroPolynomial  -> f ≡ 0: todo ℝ é conjunto-zero — isolamento sem sentido (InvalidArgument);
 *   SturmOverBudget -> passos/bits/unidades de avaliação estouraram o teto configurado
 *                      (ResourceLimit) — polinômio de grau alto ou coeficientes que explodem
 *                      RECUSAM com nome, nunca devolvem result parcial calado. */
enum class RootIsolationRefusal {
  None = 0,
  NotAPolynomial,
  ZeroPolynomial,
  SturmOverBudget
};

/**
 * @details Devolve o literal ASCII canônico de uma causa de recusa do isolamento de raízes reais.
 * @param refusal causa de recusa a nomear
 * @return literal ASCII da causa; "?" para valor fora da tabela.
 */
SYMMATH_API const char* root_isolation_refusal_name(RootIsolationRefusal refusal);

/* Tetos configuráveis (o chamador aperta para alvos embarcados; defaults comportam o desktop).
 * Os três tetos são INDEPENDENTES de propósito: profundidade barra bisseção patológica, bits
 * barra explosão de coeficientes na cadeia de Sturm, unidades barra custo total de Horner. */
struct RootIsolationOptions {
  long long max_bisection_steps = 64;        // profundidade máxima por subproblema de bisseção
  int max_coefficient_bits = 512;            // guarda de magnitude (bit_length) dos coeficientes
  std::size_t max_sturm_evaluations = 100000; // unidades totais de avaliação (Horner/ponto)
};

/* Uma raiz real certificada: localizacao disjunta das irmãs, ordenação crescente garantida pelo
 * vetor que a carrega. `point_exact` distingue o singleton racional exato do intervalo aberto. */
struct IsolatedRealRoot {
  RationalInterval interval;   // lo < raiz < hi (aberto); lo==hi sse point_exact
  bool point_exact = false;
};

struct RootIsolationResult {
  /* Raízes reais DISTINTAS de f em ordem crescente de localização, localizações disjuntas.
   * Vazio + complete=true é PROVA de ausência de raiz real (ex.: x^2+1). */
  std::vector<IsolatedRealRoot> roots;
  /* true ⇔ TODAS as raízes reais de f foram capturadas (Sturm fecha o eixo inteiro). */
  bool complete = false;
  RootIsolationRefusal refusal = RootIsolationRefusal::None;
  FailureKind failure = FailureKind::None;   // espelho normativo: InvalidArgument / ResourceLimit
  /* Custo medido (diagnóstico/ROM): unidades de avaliação Horner gastas nesta chamada. */
  std::size_t evaluations = 0;

  /**
   * @details Indica se o isolamento concluiu sem recusa, ou seja, sem nenhuma causa de recusa registrada.
   * @return true quando não há recusa; false quando há recusa nomeada.
   */
  SYMMATH_API bool ok() const { return refusal == RootIsolationRefusal::None; }
};

/**
 * @details Isola as raízes reais distintas de um polinômio univariado em racionais, devolvendo cada raiz como intervalo racional certificado ou ponto exato.
 * @param poly polinômio a isolar
 * @param variable átomo univariado do polinômio
 * @param options tetos configuráveis de bisseção, bits de coeficiente e avaliações
 * @return raízes distintas em ordem crescente com flag de completude; fora da família ou com orçamento estourado, recusa nomeada com raízes vazias e completude falsa.
 */
SYMMATH_API RootIsolationResult isolate_real_roots(const Expression& poly,
                                                   const Expression& variable,
                                                   const RootIsolationOptions& options = {});

}  // namespace symmath